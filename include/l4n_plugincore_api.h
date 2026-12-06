// L4N_PluginCore 对外 API —— 核心插件与消费者共用(正本只存
// L4N_PluginCore/,消费者构建经 -I 引用、无本地副本——头平
// 台化,0.18.0 起;此前"每家一份逐字节一致副本"的规矩作废)。
//
// 设计守则(2026-11-30 定):
//  1. 跨 DLL 只传 C 结构体与函数指针,不传 C++ 对象、不共 CRT。
//  2. 函数表只许在尾部追加字段,不许改已有字段的顺序/签名;
//     改版时 L4N_PLUGINCORE_API_VERSION +1,消费者按 size 字段判读。
//  3. 核心只提供机制(钩子/事件/面板访问),不提供策略:不读
//     消费者的配置,不替消费者做开关决定。
//  4. 消费者拿不到 API(核心未加载/版本过高)必须软失败:关掉
//     依赖核心的功能并留一行日志,绝不崩溃。
//  5. owner 是订阅者的身份令牌(建议用自己的 HMODULE):核心只
//     做相等比较,用于 UnsubscribeAll 一次性退订。
//  6. 所有回调都在游戏主线程、于事件/Paint 的原始时机同步调
//     用;回调里不要阻塞、不要做长时间工作。
#pragma once

#define L4N_PLUGINCORE_API_VERSION 18
#define L4N_PLUGINCORE_MODULE_NAME L"L4N_PluginCore.dll"
#define L4N_PLUGINCORE_GETAPI_SYMBOL "L4NPluginCore_GetApi"

// 游戏事件订阅回调:evt 是 IGameEvent 的不透明指针,只许用本表
// 的 EventGet* 取值,不要自己解它的虚表。
typedef void (*L4NPluginCoreEventFn)(void* ctx, const char* name, void* evt);
// Paint 分发回调:phase 0 = 原版 Paint 之前,1 = 之后;mode 是
// VEngineVGui::Paint 的原始 mode 参数。
typedef void (*L4NPluginCorePaintFn)(void* ctx, int phase, int mode);
// 通道订阅回调(发布/订阅):data/size 由发布方定义,订阅方先验
// size 再读。通道名与数据布局的约定归发布方与订阅方之间(如技
// 能播报的分类事件结构体),不归核心管。
typedef void (*L4NPluginCoreChannelFn)(void* ctx, const void* data, unsigned size);
// 生命周期分发回调:what 取 L4N_LC_* 之一,map 为原始地图名
// (L4N_LC_LEVEL_SHUTDOWN 时为 nullptr)。
typedef void (*L4NPluginCoreLifecycleFn)(void* ctx, int what, const char* map);
enum {
    L4N_LC_LEVEL_INIT = 0,
    L4N_LC_LEVEL_SHUTDOWN = 1,
    L4N_LC_LEVEL_INIT_PRE_ENTITY = 2
};

// PerfSnapshot 的输出结构(纯 C 布局,跨 DLL 安全)。
typedef struct L4NPerfModule {
    char name[32];          // 模块名(截断)
    unsigned samples;       // 窗口内样本数
    unsigned sharePermille; // 占窗口总样本的千分比
} L4NPerfModule;
typedef struct L4NPerfStats {
    unsigned totalSamples;  // 窗口内总样本
    unsigned periodMs;      // 窗口时长(毫秒)
    unsigned tickGapCount;  // 当前分段 >=100ms 的 Tick 间隔数
    unsigned tickGapAvgMs;  // 当前分段 Tick 间隔平均
    unsigned tickGapMaxMs;  // 当前分段 Tick 间隔最大
    unsigned moduleCount;   // 已追踪模块数
} L4NPerfStats;

// ---- (v8)菜单状态机【0.18.0 起废弃:KV 分发死桩】 ----
// 本节的行模型/深度/_refresh 语义是宿主 KeyValues 通道的历
// 史机制:各插件旧菜单拆除后已无调用方,RegisterMenu /
// MenuBuildPage / MenuDispatch 自 0.18.0 起为恒 false /
// nullptr 死桩(表项按尾部追加守则保留占位,签名冻结)。
// 菜单现只经 v9 自绘会话;L4NMenuRow 等类型定义仍由 v9 共
// 用,不随本节废弃。UnregisterMenu 保真(兼作自绘注册的注
// 销口)。以下原文保留作历史记录,不再描述现行行为。
// 消费者注册类型化行描述符,核心负责页面生成/序列化、唯一分
// 发与值语义;消费者保留自己的 RequestHudMenu / MenuCallback
// 作两行转发器:
//   RequestHudMenu(false) -> api->MenuBuildPage(owner, 0)
//   MenuCallback(ud)      -> api->MenuDispatch(owner, (unsigned)ud)
// 生成文本里的 callback 地址填注册时给的 trampoline(消费者自
// 己的 MenuCallback 转发器地址),与旧制每插件自带回调一致。
//
// 行模型(配置的活镜子):build 回调在每次生成/分发时被调用,
// 纯读消费者当前配置填充描述符数组(返回行数,-1 = 无此页,
// titleOut 必须给出页标题宽串);标量行的 value 指向消费者拥
// 有的 int 值单元,核心按行语义改写单元后才调 action 通知
// (ctx, page, rowId, bit),消费者在通知里落盘/生效。bit 仅
// MULTI 时为位序,其余为 -1。action 返回值仅对 ACTION 行有
// 意义:非 0 = 请求原地重显当前页(仅深度 <=2 生效);值行变
// 更后深度 <=2 自动重显,深度 >=3 不重显。build/action 回调
// 内不得重入 Menu* 函数。
//
// 深度与 _refresh(规范 7.8,状态机机械执行):根页深度 1,经
// SUBMENU 逐层 +1;深度 <=2 的页生成文本带 "_refresh" "1"
// (宿主周期重取,标签里的现值常新;重取时导航栈按 [主页,
// 当前页] 重建,深度 <=2 无损失);深度 >=3 永不带,且禁止出
// 现值行(TOGGLE/NUMBER/CHOICE/MULTI)——生成时检出记一行
// 日志并把违规行降为只读信息行。未经分发到达的非根页按深
// 度 3 处理。分发不设总开关门禁(菜单是把总开关打开的路径,
// 门禁归消费者自己的 action)。
//
// user_data 打包(32 位,分发据此定位):
//   bits  0..7   展开后行序号(生成时的行索引)
//   bits  8..15  页 id
//   bits 16..23  注册槽序号
//   bits 24..31  魔数 0x4D,防旧 user_data/误触串扰
typedef const char* (__cdecl* L4NMenuCallbackFn)(void* userData);
typedef struct L4NMenuRow L4NMenuRow;
typedef int (*L4NMenuBuildFn)(void* ctx, int page, const WCHAR** titleOut, L4NMenuRow* rows, int cap);
typedef int (*L4NMenuActionFn)(void* ctx, int page, int rowId, int bit);
enum {
    L4N_MR_INFO = 0,    // 只读信息行:标签即全文(值在生成时烤入)
    L4N_MR_TOGGLE = 1,  // 开关:*value 0/1,点按翻转;标签后加 [0/1]
    L4N_MR_NUMBER = 2,  // 数值:*value 点按 +step 并夹紧 [minValue,maxValue];标签后加 [值]
    L4N_MR_CHOICE = 3,  // 档位:*value 为 choices 下标,点按循环;标签后加 [当前档名]
    L4N_MR_MULTI = 4,   // 多选:一个描述符展开为逐位行,bits[i] 对应 *value 第 i 位,点按翻位;每行标签后加 [0/1]
    L4N_MR_ACTION = 5,  // 动作行:只通知,不带值
    L4N_MR_SUBMENU = 6, // 子菜单:target 为目标页 id,不通知
    L4N_MR_CVAR = 7     // 原生 cvar 行(宿主左右步进):cvarName + minValue/maxValue/step 作 min/max/delta;核心不接管,消费者自行轮询该 cvar
};
struct L4NMenuRow {
    int type;                     // L4N_MR_*
    const WCHAR* label;           // 基础标签(宽串;仅生成/分发调用期间需有效)
    int id;                       // 消费者定的稳定行 id(页内唯一),动作通知回传
    int* value;                   // TOGGLE/NUMBER/CHOICE/MULTI 的值单元(消费者拥有)
    int minValue, maxValue, step; // NUMBER 夹紧/步进;CVAR 行作 min/max/delta
    const WCHAR* const* choices;  // CHOICE 档名表
    int choiceCount;              // CHOICE 档数
    const WCHAR* const* bits;     // MULTI 位标签表:bits[i] <-> (*value>>i)&1
    int bitCount;                 // MULTI 位数(1..31)
    const char* cvarName;         // CVAR 行的 cvar 名
    int target;                   // SUBMENU 目标页 id(int;平台自家页 id 可超过 255,见 v14 节使用页区间)
};

// ---- (v9)自绘会话扩展 ----
// 渲染出口之二:核心自绘(与宿主同风格的 ISurface 即时绘制)。
// 注册 Ex 后,消费者可经 MenuSessionShow 把自己的菜单开进自
// 绘会话;会话内核心每 Paint 帧重跑 buildEx 现算行快照直接
// 绘制(光标/滚动/翻页全在核心侧),按键经 actionEx 回通知
// (带语义键与修饰键)。注册槽由 RegisterMenuEx 独占
// (0.18.0 起 RegisterMenu 已死桩,不再提供 ctx):buildEx /
// actionEx 收到的 ctx 恒为 nullptr,消费者用自家全局/静态
// 状态即可。
//
// 样式平行结构:buildEx 除 rows 外另填 styles(与 rows 同
// 序同长;元素全 0 = 默认样式)。颜色 0xRRGGBBAA,0 = 跟随
// 默认。行数组元素步距冻结,扩展只走平行结构/表尾追加。
//
// v11(0.13.0):注释行标志 L4N_MRS_NOTE 正式进头,开放给
// 消费者(此前自 0.10.0 起只在核心内部定义,值同为 2)。
// 这是常量开放,不是表扩展:函数表未追加任何字段,version
// 升至 11 只为让消费者在绑定时可判读(旧核心不识此位,
// 消费者应按 version>=11 门控,见 L4N_MRS_NOTE 注释)。
//
// buildEx 频率 = 每 Paint 帧(会话可见时):必须纯读现算、
// 快速返回,重活禁止入内。actionEx 在主线程同步调用,不
// 要阻塞。值语义与 v8 一致:核心先写值单元再通知;key 告
// 诉消费者本次变更的按键(ACTION 行只在 ACTIVATE 通知;
// PAGE_UP/PAGE_DOWN/REFRESH 也通知 actionEx,值不变,消费
// 者可忽略)。自绘下 CVAR 行无宿主步进可依托:渲染为只读
// 信息行样式且不可激活,消费者应改用 TOGGLE/NUMBER 语义
// (核心自家菜单的日志行即如此处理)。
typedef struct L4NMenuRowStyle {
    unsigned colorText;         // 文本色 0xRRGGBBAA,0 = 默认
    unsigned colorBg;           // 行背景色 0xRRGGBBAA,0 = 不画
    unsigned flags;             // L4N_MRS_*
} L4NMenuRowStyle;
enum {
    L4N_MRS_DISABLED = 1,       // 禁用行:灰显、不可激活、光标跳过
    L4N_MRS_NOTE = 2            // 注释行(v11 起开放):不可选(光标跳过)、不占编号,标题色 + 独立注释字号渲染,超宽按面板可用宽折行;仅 INFO 行有意义。KV 通道无样式通道,该行即普通信息行。绑定核心 version<11 时无此位定义,消费者不得置位(退化为普通 INFO 行)
};
enum {
    L4N_MK_NONE = 0,
    L4N_MK_ACTIVATE = 1,        // Enter / 数字键直达
    L4N_MK_LEFT = 2,            // 左方向键(步进 -)
    L4N_MK_RIGHT = 3,           // 右方向键(步进 +)
    L4N_MK_PAGE_UP = 4,         // - 键滚动一页(通知选中行,值不变)
    L4N_MK_PAGE_DOWN = 5,       // + 键滚动一页(同上)
    L4N_MK_REFRESH = 6,         // R 键(同上)
    L4N_MK_SELECT = 7           // 选中行变化通知(v17 起):仅向经 MenuSetSelectNotify 订阅的 owner 分发,参数为新选中行的 (page,rowId,bit);选中消失或会话关闭时以 rowId=-1 分发(清除)。未订阅的 owner 永不收到本 key——既有消费者把未知 key 一律按激活处理,不得无条件广播
};
enum {
    L4N_MM_SHIFT = 1,           // Shift 按住(NUMBER/CHOICE 步进 x10)
    L4N_MM_CTRL = 2
};
// buildEx:同 L4NMenuBuildFn,多一个 styles 出参(可整体留 0)。
typedef int (*L4NMenuBuildExFn)(void* ctx, int page, const WCHAR** titleOut, L4NMenuRow* rows, L4NMenuRowStyle* styles, int cap);
// actionEx:同 L4NMenuActionFn,多 key(L4N_MK_*)与 mods(L4N_MM_*);返回值忽略(自绘每帧重建,无"重显"概念)。
typedef int (*L4NMenuActionExFn)(void* ctx, int page, int rowId, int bit, int key, int mods);

// ---- (v13)颜色使用登记与平台指令指定 ----
// 消费者在设置加载/重载后把自己引用的平台颜色登记给核心:
// 每条 = 引用的颜色名 + 使用键名标签。核心据此把「自定义
// 颜色列表」里被用到的颜色升为可进入的子菜单页(逐行列
// 「使用键名 — 来源插件」),并支撑平台指令
// l4n_plugincore_color 按「插件名 键名 [颜色名]」指定/
// 回显。登记是纯信息申报:核心不解析消费者的配置、不替
// 消费者决定颜色,只做名录与路由。
//
// 登记语义:按 owner 整体替换——每次调用先清该 owner 的旧
// 集合再装新集合;count=0 即清空。UnsubscribeAll 连带清。
// pluginName 是来源插件的英文名(如 "InfoList"),登记时
// 传入、随每条使用记录展示,也是平台指令的寻址名(ASCII
// 大小写不敏感)。读侧性质,不受核心总开关门控(它支撑菜
// 单展示,同菜单例外)。
//
// 可指定键:assignable=true 的条目即该插件的一个"可指定
// 颜色键"——同一 (owner, keyLabel) 至多登记一条
// assignable(使用登记本身可多条:同一键在不同取值下可引
// 用不同颜色,如 InfoList 阈值组合,每组合一条、
// assignable=false)。assignable 的 keyLabel 是平台指令
// 的寻址 token,不得含空格/Tab/逗号(非 assignable 的标
// 签只展示,可含空格)。
// get/set 是该键的读写回调:
//   get(ctx, out, cap):把该键当前指定的文本(颜色名,或
//     字面值 R,G,B[,A])写进 out(NUL 结尾),返回写入长
//     度,失败返回 -1。平台指令两参形式经此回显。
//   set(ctx, colorName):平台已校验 colorName 在 [Colors]
//     注册表中存在(传入注册表里的规范名);消费者把该键
//     改指定为此名、即时生效并保存自家 settings.ini,
//     返回是否成功。
// 回调都在主线程同步调用,不要阻塞。
typedef int (*L4NColorKeyGetFn)(void* ctx, char* out, unsigned cap);
typedef bool (*L4NColorKeySetFn)(void* ctx, const char* colorName);
typedef struct L4NColorUse {
    const char* colorName;   // 引用的颜色名([Colors] 注册表口径,ASCII 大小写不敏感;可指向未定义的名,仅作展示与路由)
    const char* keyLabel;    // 使用键名标签(如 "Default_Tank";阈值组合写"键名+阈值"形式,由消费者自定)
    bool assignable;         // true = 可经平台指令指定(须 get/set 非空)
    L4NColorKeyGetFn get;    // assignable 时必填
    L4NColorKeySetFn set;    // assignable 时必填
    void* ctx;               // 回调上下文(消费者自有)
} L4NColorUse;

struct L4NPluginCoreApi {
    unsigned size;     // 本结构体字节数(版本判据)
    unsigned version;  // = L4N_PLUGINCORE_API_VERSION

    // ---- 游戏事件总线 ----
    // 按名订阅游戏事件。核心持有唯一的 IGameEventListener2,按
    // 全部订阅名的并集向引擎注册,命中后逐个分发。同 owner 同
    // 名同回调重复订阅只记一份。返回 false = 表满或参数非法。
    bool (*SubscribeEvent)(void* owner, const char* name, L4NPluginCoreEventFn fn, void* ctx);
    // 退订某 owner 的全部订阅(事件/Paint/通道/生命周期/菜单五类一起清)。
    void (*UnsubscribeAll)(void* owner);
    int (*EventGetInt)(void* evt, const char* key, int dflt);
    float (*EventGetFloat)(void* evt, const char* key, float dflt);
    const char* (*EventGetString)(void* evt, const char* key);  // 读不到返回 ""

    // ---- Paint 分发 ----
    // 核心持有唯一的 VEngineVGui001 槽 14 钩子,按订阅顺序在原
    // 版 Paint 之前(phase 0)、之后(phase 1)各分发一轮。返回
    // false = 表满。
    bool (*SubscribePaint)(void* owner, L4NPluginCorePaintFn fn, void* ctx);

    // ---- 通用通道(发布/订阅) ----
    bool (*SubscribeChannel)(void* owner, const char* channel, L4NPluginCoreChannelFn fn, void* ctx);
    // 同步分发给该通道的全部订阅者;没有订阅者时什么都不做。
    void (*Publish)(const char* channel, const void* data, unsigned size);

    // ---- PZ 记录面板(布局为离线 RE 实证,见 SkillReport 0.5.12) ----
    // 面板对象/句柄;未找到时分别返回 nullptr/0(内部会尝试现找)。
    void* (*PzPanelObject)();
    unsigned (*PzPanelHandle)();
    // 条目 i(0..4)的标签对象;未绑定返回 nullptr。
    void* (*PzEntryLabel)(int i);
    // 条目 i 的 type:1..6 击杀类 / 7..14 伤害 / 15..23 奖励;
    // 读不到返回 -1。
    int (*PzEntryType)(int i);
    // label4background 的 VPANEL 句柄(背景几何只认它);未找到
    // 返回 0。
    unsigned (*PzBgHandle)();

    // ---- (v2)事件补读 ----
    const char* (*EventGetName)(void* evt);  // 事件名,读不到返回 ""

    // ---- (v2)PZ 写侧与记录操作 ----
    // 标签文本读(TextImage 直读,虚表校验)/写(标签虚表槽 211,
    // 与游戏自己写标签同一槽)/内容尺寸(槽 215,同步精确)。
    bool (*PzReadLabelText)(void* label, WCHAR* out, unsigned cap);
    bool (*PzWriteLabelText)(void* label, const WCHAR* text);
    bool (*PzLabelContentSize)(void* label, int* w, int* t);
    // 标签所属条目序号(0..4);不属于任何条目返回 -1。条目
    // type 判读与 PzEntryType 组合使用。
    int (*PzEntryIndexOfLabel)(void* label);
    // 注入一条记录:AddRecord 运行时验签(函数头 + 词条表引用)
    // 通过才调用;面板由核心内部定位。type 1 = 击杀类。
    bool (*PzAddRecord)(int type, void* actorEnt, void* targetEnt);
    // 整条改写:写文本并同步背景条(绝对式,0.2.1 起:背景宽
    // = 文本宽 + 平台记住的实测边距 bgPad(跨图跨会话持
    // 久,干净样本持续核对订正,0.24.29);对齐位移按面板
    // 自身对齐模式与当前宽算)。消费者不要自己动背景几何。
    void (*PzRewriteLabel)(void* label, const WCHAR* text);

    // ---- (v2)实体数据(只取数据,不做判定) ----
    void* (*EntFromIndex)(int index);
    int (*EntIndexForUserId)(int uid);
    void* (*EntFromUserId)(int uid);
    // 玩家名(userid -> 引擎玩家信息表;机器人重名的 "(1)" 前缀
    // 已剥离,与面板渲染一致)。失败返回 false,out 置空。
    bool (*PlayerNameForUserId)(int uid, char* out, unsigned cap);
    // 按索引读实体的 int 型网络属性(偏移由核心按类表解析并
    // 缓存);实体/属性不存在返回 dflt。
    int (*EntPropIntByIndex)(int index, const char* prop, int dflt);
    // 索引处实体的类名(如 DT_TerrorPlayer 对应的 C++ 类名);
    // 读不到返回 ""。
    const char* (*EntClassNameByIndex)(int index);
    int (*LocalPlayerIndex)();
    // 实体索引 -> userid(引擎玩家信息表);读不到返回 0。
    int (*PlayerUserIdForIndex)(int index);
    // (v2 补)事件 bool 字段读取。
    bool (*EventGetBool)(void* evt, const char* key, bool dflt);
    // ---- v3(0.3.0):性能采样快照(PerfWatch 集成) ----
    // window: 0 = 最近 60 秒窗口, 1 = 当前地图分段(未进图时
    // 为整会话累计)。out 按样本数降序填充,返回填充条数;
    // stats 可为 nullptr。仅主线程调用。
    int (*PerfSnapshot)(int window, L4NPerfModule* out, unsigned cap, L4NPerfStats* stats);
    // ---- v4(0.4.0):生命周期钩子分发 ----
    // 核心独占 ServerGameDLL005 LevelInit(2)/LevelShutdown(6)
    // 与 VClient016 LevelInitPreEntity(4) 三个虚表钩子,消费
    // 者订阅分发,只做判断与处理,不再各自装钩。分发时点:
    // L4N_LC_LEVEL_INIT 在原函数执行前,另两个在原函数执行
    // 后。回调在主线程同步执行;核心总开关关闭时不分发(钩
    // 子本体仍透传原函数)。
    bool (*SubscribeLifecycle)(void* owner, L4NPluginCoreLifecycleFn fn, void* ctx);
    // ---- v5(0.5.0):通用 IPanel 操作(TeamPanel 面板层) ----
    // 槽位全部二进制实证(规范 22 章):GetSize 5 / GetAbsPos 10 /
    // SetVisible 14 / IsVisible 15 / GetChildCount 17 /
    // GetChild 18 / GetName 36。句柄为 VPANEL 句柄(与 Pz* 同类)。
    // 读侧不设总开关门禁(数据获取);PanelSetVisible 是写侧,
    // 核心总开关关闭时不执行(红线)。失败语义:读不到返回
    // 0/"",GetSize/GetAbsPos 输出先置 0。
    void (*PanelGetSize)(unsigned handle, int* w, int* h);
    void (*PanelGetAbsPos)(unsigned handle, int* x, int* y);
    int (*PanelIsVisible)(unsigned handle);
    void (*PanelSetVisible)(unsigned handle, int visible);
    int (*PanelGetChildCount)(unsigned handle);
    unsigned (*PanelGetChild)(unsigned handle, int index);
    const char* (*PanelGetName)(unsigned handle);
    // ---- v6(0.6.0):实体数据补:向量属性 ----
    // 按索引读实体的 vec3 型网络属性(如 m_vecOrigin);偏移
    // 解析与缓存同 EntPropIntByIndex。失败返回 false,out
    // 三元置 0。
    bool (*EntPropVectorByIndex)(int index, const char* prop, float out[3]);
    // (v6 未发布补齐)按索引读实体的 byte 型网络属性(m_lifeState /
    // m_isGhost / m_isIncapacitated / m_bIsOnThirdStrike 等单字节
    // 属性);解析与缓存同 EntPropIntByIndex,读宽 1 字节。实体/
    // 属性不存在返回 dflt。
    int (*EntPropByteByIndex)(int index, const char* prop, int dflt);
    // ---- v7(0.7.0):实体属性偏移直查 ----
    // 返回索引处实体所属类上 prop 的偏移(核心按类解析并
    // 缓存);实体/属性不存在返回 -1。高频消费者(扫描/绘制
    // 热路径)按类缓存偏移后直读实体内存,避免逐次值级调用
    // 的虚表/校验开销;偏移只许用于读取该类实体,禁止跨类
    // 复用。读侧不设总开关门禁(数据获取)。
    int (*EntPropOffsetByIndex)(int index, const char* prop);
    // ---- v8(0.8.0):菜单状态机【0.18.0 起废弃:死桩】 ----
    // RegisterMenu/MenuBuildPage/MenuDispatch 自 0.18.0 起
    // 为恒 false/nullptr 死桩:宿主 KeyValues 分发已随各插
    // 件旧菜单拆除而无调用方,表项按尾部追加守则保留占位、
    // 签名冻结。菜单只经 v9 自绘会话。UnregisterMenu 保
    // 真:注销该 owner 的自绘注册并收起其会话(Unsubscribe-
    // All 连带调用)。
    bool (*RegisterMenu)(void* owner, L4NMenuCallbackFn trampoline, L4NMenuBuildFn build, L4NMenuActionFn action, void* ctx);  // 【废弃死桩】恒 false
    void (*UnregisterMenu)(void* owner);
    const char* (*MenuBuildPage)(void* owner, int page);  // 【废弃死桩】恒 nullptr
    const char* (*MenuDispatch)(void* owner, unsigned userData);  // 【废弃死桩】恒 nullptr
    // ---- v9(0.9.0):自绘菜单会话 ----
    // 注册自绘扩展(与 RegisterMenu 共用注册槽;buildEx 必
    // 填,actionEx 可为 nullptr —— 此时值行通知退回
    // RegisterMenu 的 action,不带按键参数)。返回 false =
    // 表满/参数非法。UnsubscribeAll/UnregisterMenu 连带收
    // 起该 owner 的会话。
    bool (*RegisterMenuEx)(void* owner, L4NMenuBuildExFn buildEx, L4NMenuActionExFn actionEx);
    // 会话控制:同一时刻只有一个会话(后开顶掉先开)。Show
    // 把 owner 的菜单从根页开进自绘会话(owner 须已注册
    // Ex 出口);Hide 收起当前会话(任意 owner 可
    // 调);Owner 返回当前会话的 owner(无会话 = nullptr)。
    // 会话绘制/输入不判核心总开关(菜单是重开总开关的路
    // 径,同 v8 分发例外);会话只存在于游戏内(引擎
    // IsInGame && IsConnected),离开游戏自动收起。
    bool (*MenuSessionShow)(void* owner);
    void (*MenuSessionHide)();
    void* (*MenuSessionOwner)();
    // ---- v10(0.9.4):命名颜色注册表 ----
    // 按名解析核心 [Colors] 注册表里的命名颜色(定义存核心
    // 自己的 settings.ini [Colors] 节,由命令
    // l4n_plugincore_color 维护;方案迁自 InfoList)。名字
    // 精确匹配(ASCII 大小写不敏感,同 InfoList SameAscii)。
    // 找到返回 true 且 *outRgba 写 0xRRGGBBAA;查无此名
    // 返回 false 且 *outRgba 写 White(255,255,255,255)
    // 通用回退。outRgba 可为 nullptr(只问在不在)。读侧,
    // 不设总开关门禁(数据获取,同 EntProp* 纪律)。
    bool (*ColorResolve)(const char* name, unsigned* outRgba);
    // ---- v12(0.17.0):平台总开关查询 ----
    // 返回 PluginCore 自家总开关(cfgEnabled)的当前值。消费者
    // 的生效判定 = 自家总开关 && 本查询(有效开关,规范 21.4
    // 平台总门禁):平台关 => 消费者停算、停绘、停日志(菜单
    // 页构建与操作除外,见规范 7.13)。读侧,不受任何门控
    // (它就是门本身)。消费者按绑定 version>=12 && 指针非空
    // 判一次可用性;不可用(旧核心)时平台视为开。
    bool (*PlatformEnabled)();
    // ---- v13(0.18.0):颜色使用登记 ----
    // 按 owner 整体替换登记(语义见上方 L4NColorUse 节):
    // 每次调用先清该 owner 的旧集合再装新集合,count=0 =
    // 清空;UnsubscribeAll 连带清。返回 false = 参数非法
    // (pluginName/条目校验不过)或内存分配失败——登记存
    // 储自 0.24.21 起为动态结构,无 owner / 条目条数上
    // 限(本注释随 v18 同步,旧「上限 8 / 128」文案作
    // 废)。登记不要求 colorName 已在注册表中定义(可先
    // 引用后定义;解析回退归 ColorResolve 口径)。读侧,
    // 不受总开关门控。
    bool (*RegisterColorUses)(void* owner, const char* pluginName, const L4NColorUse* uses, unsigned count);
    // ---- v14(0.23.0):菜单行默认值供给(语义见上方 v14 节) ----
    // buildEx 内调用:按描述符下标给本页可调行供给出厂默认
    // 值;平台调用时即拷贝。旧核心无此字段,消费者按
    // version/size/指针判读后才可调用。
    void (*MenuSetRowDefaults)(const int* defValues, const unsigned char* hasDef, int count);
    // ---- v15(0.24.5):菜单行值偏移供给(语义见下方 v15 节) ----
    // buildEx 内调用:按描述符下标给本页颜色展示行供给值段
    // 起始字符位;平台调用时即拷贝。旧核心无此字段,消费者按
    // version/size/指针判读后才可调用。
    void (*MenuSetRowValueOff)(const int* offs, int count);
    // ---- v16(0.24.9):菜单行值文本供给(语义见下方 v16 节) ----
    // buildEx 内调用:按描述符下标给本页 NUMBER 行供给值段
    // 的替代文本;平台调用时即拷贝。旧核心无此字段,消费
    // 者按 version/size/指针判读后才可调用。
    void (*MenuSetRowValueText)(const WCHAR* const* texts, int count);
    // ---- v17(0.24.20):菜单选中变化通知订阅(语义见下方 v17 节) ----
    // 消费者注册后调用一次订阅:平台在选中行变化时经其
    // actionEx 以 L4N_MK_SELECT 通知。旧核心无此字段,消费
    // 者按 version/size/指针判读后才可调用。
    bool (*MenuSetSelectNotify)(void* owner, bool want);
    // ---- v18(0.24.29):服务器 vanilla 代存查询 ----
    // 返回平台代存的最近一次 server_spawn 的 vanilla 原
    // 值(-1 = 未知 / 0 / 1)。平台内部观察不随总开关停
    // (窄例外:关着时只记这一个字节),断开连接清回未
    // 知。读侧,不设总开关门禁(数据获取);平台只存原始
    // 事实,是否据此锁定/限距等结论归消费者自家政策。
    int (*ServerVanilla)();
};

// ---- (v14)菜单行默认值通道 ----
// 消费者在 buildEx 返回前调用一次 MenuSetRowDefaults,给本
// 页的可调行(数字 / 选择 / 开关 / 多选位)供给出厂默认值:
// 两数组与 rows 同序同长(描述符下标空间),defValues[i] 按
// 行型解释 —— 数字 = 默认整数值、选择 = 默认下标、开关 =
// 0/1、多选位 = 默认掩码;hasDef[i] 非 0 才表示该行有默认
// 值。平台在调用时即拷贝,数组可为栈上临时量;count 应与本
// 次 buildEx 返回的描述符数一致(超出部分忽略)。
// 渲染口径:可调行被选中且当前值等于其默认值时,其值段以
// 平台「默认值颜色」(DefaultColor,[MenuStyle] 引用、
// [Colors] 定义)绘制 —— 值段着色优先级:默认值颜色 >
// 值颜色 ValueColor > 选中色,仅作用于值段,名称段不变;
// 未选中、或当前值已偏离默认时,值段仍走值颜色。
// 判读纪律(与既有 feature-gate 同款):消费者在绑定时按
// version>=14 && size 覆盖本字段 && 指针非空判一次可用
// 性;不可用(旧核心)时不调用 —— 无默认值标记,其余行为
// 不变。旧消费者从不调用时平台无默认值数据,同样不标
// 记。本通道不改行结构与步距(平行供给,不进 L4NMenuRow)。

// ---- (v15)菜单行值偏移通道 ----
// 消费者在 buildEx 返回前调用一次 MenuSetRowValueOff,给本
// 页的颜色展示行(纯展示 INFO 行,标签形如「名：R,G,B,A」)
// 供给值段的起始字符位:offs 与 rows 同序同长(描述符下标
// 空间),offs[i] = 第 i 行标签内数值段的起始字符位(相对
// 标签首字),-1 或越界(>= 标签长度) = 该行不分段。平台在
// 调用时即拷贝,数组可为栈上临时量;count 应与本次 buildEx
// 返回的描述符数一致(超出部分忽略)。
// 渲染口径:带有效偏移且 styles.colorText 非 0 的展示行分
// 段绘制 —— 名称段走仅显示行色(选中/闪烁时走选中/闪烁
// 色),数值段以 colorText(提亮后的定义色,同平台
// RowShowColor 口径)绘制、盖过选中;与平台自家颜色行同
// 一口径(规范 7.13)。colorText 的提亮仍由供给侧负责(平
// 台不代劳,同 v10 展示色纪律)。
// 判读纪律(与既有 feature-gate 同款):消费者在绑定时按
// version>=15 && size 覆盖本字段 && 指针非空判一次可用
// 性;不可用(旧核心)时不调用 —— 颜色展示行退化为整行取
// colorText 渲染(v15 之前的消费者口径),其余行为不变。
// 本通道不改行结构与步距(平行供给,不进 L4NMenuRow)。

// ---- (v16)菜单行值文本通道 ----
// 消费者在 buildEx 返回前调用一次 MenuSetRowValueText,给
// 本页的 NUMBER 行供给值段的替代文本:texts 与 rows 同序
// 同长(描述符下标空间),texts[i] 非空时该行值段以该文本
// 呈现(形如「名 [文本]」,替代格式化整数,毫秒单位制式
// 让位);texts[i] 为空指针或空串 = 该行不替代、照旧。
// 平台在调用时即拷贝,字符串可为栈上临时量;每行文本上
// 限 32 字符,超长截断;count 应与本次 buildEx 返回的描
// 述符数一致(超出部分忽略)。
// 渲染口径:替代只改值段的文本内容 —— 值段着色规则不变
// (值颜色 / 默认值颜色的判定恒按行的数值,不按文本);
// 步进、钳界、落盘等行为与文本无关,菜单里改值后由消费
// 者在下一次 buildEx 重新供给文本(例如 0 显示「不限
// 制」、其余显示数字)。
// 判读纪律(与既有 feature-gate 同款):消费者在绑定时按
// version>=16 && size 覆盖本字段 && 指针非空判一次可用
// 性;不可用(旧核心)时不调用 —— 该行退化为格式化整数
// 显示,其余行为不变。本通道不改行结构与步距(平行供
// 给,不进 L4NMenuRow)。

// ---- (v17)菜单选中变化通知 ----
// 消费者经 MenuSetSelectNotify(owner, true) 订阅后,平台
// 在自绘会话的选中行发生变化时(上下移动、翻页重选、进
// 页/返回后的落点、弹出恢复),于当帧绘制前经其 actionEx
// 分发一次 key=L4N_MK_SELECT 的通知,参数为新选中行的
// (page, rowId, bit);选中消失(当前页无可落行)时 rowId
// 为 -1。选中从一个 owner 的页面移交到另一个 owner 的
// 页面时,先给旧 owner 分发 rowId=-1 的清除通知;会话关
// 闭时同样给最后持有选中的订阅者补发清除通知,订阅者
// 不必自设超时兜底。
// 订阅制是硬性纪律:既有消费者的 actionEx 把三个既有通
// 知 key(REFRESH/PAGE_UP/PAGE_DOWN)之外的 key 一律按激
// 活/步进处理(落盘乃至执行动作),平台绝不得向未订阅的
// owner 分发本 key。订阅在注册后调用一次即可,owner 注
// 销后自动失效。
// 判读纪律(与既有 feature-gate 同款):消费者在绑定时按
// version>=17 && size 覆盖本字段 && 指针非空判一次可用
// 性;不可用(旧核心)时不订阅 —— 依赖选中态的功能(如按
// 选中行预览)自动失效,其余行为不变。绑定请求字面量
// 不改。

// ---- (v18)服务器 vanilla 平台代存 ----
// server_spawn 是一次性事件:消费者在进服那一刻没在听
// (平台总开关关着时核心不分发、或插件绑定晚于事件),
// 该事件的 vanilla 字段就整会话无从补读(客户端状态里
// 没有常驻副本,GlowMark 0.138 / ThreatAlert 0.79.16 批
// 已实证)。平台自 0.24.29 起内部常驻观察 server_spawn
// 并锁存 vanilla 原值,消费者经 ServerVanilla() 现查
// ——把事件单驱动的事实变成可轮询的平台事实,与
// sv_pure 的现读同待遇。锁存纪律:平台总开关关闭期间
// 观察不停止(用户批准的窄例外:关着时平台只记这一
// 个字节,不分发、不落日志、不提供其他服务);断开连
// 接(离图)清回 -1 未知,与消费者既有的离场复位同口
// 径。平台只存原始事实(-1 / 0 / 1),不做「是否禁
// mod」之类判定——政策结论(锁定总开关、距离减半
// 等)全在消费者(耦合界限:平台只存原始事实、不存
// 结论,用户 2026-12-05 定)。
// 判读纪律(与既有 feature-gate 同款):消费者在绑定时
// 按 version>=18 && size 覆盖本字段 && 指针非空判一次
// 可用性;不可用(旧核心)时退回自家事件路径,vanilla
// 错过即整会话未知(0.24.29 之前的既有行为)。绑定请
// 求字面量不改。

// 消费者绑定示例:
//   using GetApiFn = const L4NPluginCoreApi* (__cdecl*)(unsigned);
//   HMODULE h = GetModuleHandleW(L4N_PLUGINCORE_MODULE_NAME);
//   auto getApi = h ? (GetApiFn)GetProcAddress(h, L4N_PLUGINCORE_GETAPI_SYMBOL) : nullptr;
//   const L4NPluginCoreApi* api = getApi ? getApi(2) : nullptr;
//   if (!api || api->size < sizeof(L4NPluginCoreApi)) { /* 软失败 */ }
// wantVersion 传自己期望的 API 版本:核心版本 >= 期望才返回表
// (函数表尾部追加式演进,新核心兼容旧消费者);0 或高于核心的
// 版本返回 nullptr。
typedef const L4NPluginCoreApi* (__cdecl* L4NPluginCoreGetApiFn)(unsigned wantVersion);

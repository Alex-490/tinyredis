在 MiniRedis 的主从复制模块里，首先要区分两种对象：
- 从节点自身：它是一个 Redis 服务器，主动连接主节点，接收并应用主节点的数据。
- 主节点维护的从节点连接对象：主节点用它记录某个从节点的连接、同步进度和状态。
这两个对象不能混成一个类。我建议把从节点自身设计为 ReplicaNode，把主节点一侧的连接对象设计为 ReplicaConnection。下面先给出 ReplicaNode 的完整职责、接口和成员，再说明它与主节点及其他复制组件的关系。
一、ReplicaNode 的职责
这里的 ReplicaNode 指运行在从节点 Redis 服务器内部，负责连接主节点并同步数据的对象。

它不是主节点上记录某个从节点连接状态的对象。

它的核心工作是：主动连接主节点，完成复制握手，告诉主节点自己已经同步到哪个位置；根据主节点的响应选择全量同步或部分同步；接收主节点传来的数据快照和后续命令流；把这些数据应用到本地数据库；定期向主节点报告自己的同步进度；连接断开后自动重新连接。

这个设计覆盖 MiniRedis 的基础主从复制：一个实例作为主节点，其他实例作为从节点；支持全量同步、部分同步、断线重连和异步 ACK。Redis 的实际复制机制也是以复制 ID 和复制偏移量确定数据历史及同步位置，部分同步无法完成时再进行全量同步。
Docs+2


先看它在系统中的位置：
主节点 RedisServer

ReplicationManager

ReplicationBacklog

产生数据变更命令、维护复制历史、向从节点发送数据

TCP 连接：握手、快照、命令流、ACK

从节点 RedisServer

ReplicaNode

连接管理、同步状态机、数据接收和同步进度管理


本地数据应用模块

ReplicationApplier

加载主节点快照、按顺序应用复制命令


本地 RedisServerState

从节点最终维护的数据集


一个非常重要的设计原则：ReplicaNode 不应该自己实现数据库修改逻辑，也不应该自己解析 RDB 文件。它是复制流程的协调者，真正加载快照和执行复制命令的工作交给其他模块。
二、必要的状态和辅助结构
1. ReplicaStatus
从节点不是简单地处于“连接”或“断开”两种状态。全量同步和正常接收命令的阶段有不同的处理要求，因此需要明确的状态机。
enum class ReplicaStatus {
    STOPPED,           // 尚未启动
    CONNECTING,        // 正在连接主节点
    HANDSHAKING,       // 正在进行复制握手
    WAITING_FOR_SYNC,  // 等待主节点决定同步方式
    FULL_SYNC,         // 正在接收和加载完整快照
    ONLINE,            // 正常接收复制命令
    RECONNECT_WAIT,    // 断线，等待重连
    ERROR              // 不可恢复的配置或协议错误
};


状态转换关系：
STOPPED
   |
   v
CONNECTING
   |
   v
HANDSHAKING
   |
   v
WAITING_FOR_SYNC
   |
   +--------------------+
   |                    |
   v                    v
FULL_SYNC             ONLINE
   |                    |
   +----------+---------+
              |
              v
            ONLINE
              |
         连接断开
              |
              v
       RECONNECT_WAIT
              |
              v
          CONNECTING


这里 FULL_SYNC 只有在快照完整接收、校验并成功加载后，才允许转为 ONLINE。不能收到快照的一部分就认为自己同步完成了。
2. MasterEndpoint
描述从节点要连接的主节点地址。
struct MasterEndpoint {
    std::string host;
    uint16_t port = 6379;
};


这两个字段由配置文件或者 REPLICAOF 命令提供。它们不会在普通命令执行过程中改变，只有重新配置主节点时才更新。
3. ReplicaConfig
这里保存的是从节点复制连接相关的配置，而不是整个 Redis 的配置。
struct ReplicaConfig {
    MasterEndpoint master;

    // 建立连接的超时时间
    std::chrono::milliseconds connect_timeout{5000};

    // 复制握手超时时间
    std::chrono::milliseconds handshake_timeout{5000};

    // 多久发送一次 ACK
    std::chrono::milliseconds ack_interval{1000};

    // 重连初始间隔
    std::chrono::milliseconds reconnect_initial_delay{1000};

    // 重连最大间隔
    std::chrono::milliseconds reconnect_max_delay{30000};

    // 本地接收全量同步时使用的临时文件
    std::string snapshot_temp_path;
};


这些参数由配置系统创建，再传给 ReplicaNode。连接失败时，重连间隔逐步增加，但不能超过 reconnect_max_delay。
4. ReplicationCheckpoint
这是非常重要的结构，它记录从节点已经同步到了主节点复制历史中的哪个位置。
struct ReplicationCheckpoint {
    // 主节点的复制历史标识
    std::string replication_id;

    // 已经成功应用的复制流字节偏移量
    uint64_t applied_offset = 0;
};


为什么需要这两个成员？

假设主节点发送的复制流是：
命令 A
命令 B
命令 C
命令 D
命令 E


从节点已经成功应用 A、B、C，随后网络连接断开。

重新连接时，从节点要告诉主节点：
我属于哪一段复制历史？我已经应用到哪个字节位置？

replication_id 用于识别复制历史，applied_offset 用于定位这个历史中的具体位置。

主节点可以根据这两个值判断能否只补发 D、E，而不必重新传输整个数据库。
Docs+1


这里特别强调：applied_offset 代表的是已经成功应用到本地数据库的位置，不是从 TCP 接收缓冲区中读到了多少字节。

这两个概念不能混淆。
三、ReplicaNode 需要的完整接口和成员
我建议最终接口如下。它把外部控制接口、连接事件处理、同步流程和状态管理分开。
1. 完整类定义
class ReplicaNode {
public:
    ReplicaNode(
        muduo::net::EventLoop* loop,
        ReplicaConfig config,
        std::unique_ptr<ReplicationLink> link,
        ReplicationApplier& applier,
        ReplicationCheckpointStore& checkpoint_store
    );

    ~ReplicaNode();

    // 启动从节点复制功能
    void Start();

    // 停止复制，关闭主节点连接
    void Stop();

    // 修改上游主节点
    void ChangeMaster(const MasterEndpoint& master);

    // 当前复制状态
    ReplicaStatus Status() const noexcept;

    // 是否已经连接并正常同步
    bool IsOnline() const noexcept;

    // 获取当前复制进度
    uint64_t AppliedOffset() const noexcept;

    // 获取当前主节点复制 ID
    const std::string& MasterReplicationId() const noexcept;

    // 获取复制运行信息
    ReplicaInfo GetInfo() const;

private:
    // ---------------- 连接管理 ----------------

    void ConnectToMaster();

    void OnConnected();

    void OnDisconnected();

    void OnConnectionError();

    void ScheduleReconnect();

    void CancelReconnect();

    // ---------------- 复制握手 ----------------

    void StartHandshake();

    void SendPing();

    void SendReplConf();

    void SendPsync();

    void HandleHandshakeReply(const RespValue& reply);

    // ---------------- 全量同步 ----------------

    void BeginFullSync(
        const std::string& replication_id,
        uint64_t offset
    );

    void ReceiveSnapshot(const RespValue& snapshot);

    bool InstallSnapshot();

    void FinishFullSync();

    void AbortFullSync();

    // ---------------- 部分同步 ----------------

    void BeginPartialSync();

    void FinishPartialSync();

    // ---------------- 复制命令处理 ----------------

    void ProcessReplicationStream();

    void HandleReplicationMessage(const RespValue& message);

    bool ApplyReplicationCommand(const Command& command);

    // ---------------- 复制进度 ----------------

    void UpdateAppliedOffset(uint64_t consumed_bytes);

    void SendAck();

    void ScheduleAck();

    // ---------------- 状态和错误处理 ----------------

    void SetStatus(ReplicaStatus status);

    void HandleReplicationError(const std::string& error);

private:
    // ---------------- 基础依赖 ----------------

    muduo::net::EventLoop* loop_;

    ReplicaConfig config_;

    std::unique_ptr<ReplicationLink> link_;

    ReplicationApplier& applier_;

    ReplicationCheckpointStore& checkpoint_store_;

    // ---------------- RESP 和命令解析 ----------------

    RespParser stream_parser_;

    CommandDecoder command_decoder_;

    // ---------------- 复制状态 ----------------

    ReplicaStatus status_ = ReplicaStatus::STOPPED;

    // 当前主节点的复制历史标识
    std::string master_replid_;

    // 全量同步期间暂存的新复制历史标识
    std::string pending_replid_;

    // 已成功应用的复制流偏移量
    uint64_t applied_offset_ = 0;

    // 全量同步快照对应的主节点偏移量
    uint64_t full_sync_base_offset_ = 0;

    // 当前复制流中的数据库编号
    int replication_db_index_ = 0;

    // ---------------- 全量同步状态 ----------------

    std::string snapshot_temp_path_;

    bool snapshot_received_ = false;

    // ---------------- 重连和心跳状态 ----------------

    bool stopping_ = false;

    uint32_t reconnect_attempts_ = 0;

    muduo::net::TimerId reconnect_timer_;

    muduo::net::TimerId ack_timer_;

    muduo::Timestamp last_master_message_time_;
};


这里还有三个辅助类需要明确它们的接口。它们不是 ReplicaNode 的替代品，而是它调用的底层组件。
2. ReplicationLink：复制网络连接
它专门负责从节点到主节点的 TCP 通信。

不要让 ReplicaNode 自己直接管理 Socket 的连接、部分发送、接收缓冲区和 Muduo 回调。这些事情属于网络连接层。
class ReplicationLink {
public:
    using ConnectedCallback = std::function<void()>;

    using DisconnectedCallback = std::function<void()>;

    using MessageCallback =
        std::function<void(std::string_view)>;

    ReplicationLink(
        muduo::net::EventLoop* loop,
        const MasterEndpoint& endpoint
    );

    ~ReplicationLink();

    // 注册网络事件回调
    void SetCallbacks(
        ConnectedCallback connected,
        DisconnectedCallback disconnected,
        MessageCallback message
    );

    // 建立主节点连接
    void Connect();

    // 发送完整数据
    void Send(std::string_view data);

    // 断开连接
    void Disconnect();

    // 当前连接是否可用
    bool IsConnected() const noexcept;

    // 修改连接目标
    void SetEndpoint(const MasterEndpoint& endpoint);

private:
    muduo::net::EventLoop* loop_;

    MasterEndpoint endpoint_;

    std::unique_ptr<muduo::net::TcpClient> client_;

    muduo::net::TcpConnectionPtr connection_;

    ConnectedCallback connected_callback_;

    DisconnectedCallback disconnected_callback_;

    MessageCallback message_callback_;
};


ReplicationLink 的 connection_ 表示当前与主节点建立的 TCP 连接，连接对象由 Muduo 管理。client_ 负责发起连接，回调函数则将连接建立、断开和收到字节这些事件通知给 ReplicaNode。

需要注意，Send() 必须保证数据不会因为部分写入而丢失。实际由 Muduo 的输出缓冲区负责处理，不应该让 ReplicaNode 自己管理 TCP 的部分写入细节。
3. ReplicationApplier：复制数据应用接口
这是一个非常重要的边界。

从节点收到主节点传来的命令后，需要执行这些命令修改自己的数据库。但它不能简单地调用普通客户端命令执行流程，否则可能出现：
- 从节点把主节点发来的命令再次写入自己的 AOF；
- 从节点又把命令传播给其他节点，形成不受控制的复制转发；
- 普通客户端写命令的权限检查误伤复制命令；
- 执行过程中没有区分命令来源。
所以需要一个专门的应用入口：
class ReplicationApplier {
public:
    virtual ~ReplicationApplier() = default;

    // 加载主节点发送的全量快照
    virtual bool InstallSnapshot(
        const std::string& snapshot_path
    ) = 0;

    // 应用一条来自主节点的命令
    virtual bool ApplyCommand(
        const Command& command,
        int db_index
    ) = 0;
};


它的具体实现可以复用你已经有的 CommandExecutor 和命令处理器，但是执行上下文必须明确标记为复制来源。

例如：
enum class CommandSource {
    CLIENT,
    REPLICATION
};


从节点应用复制命令时，使用：
CommandSource::REPLICATION


这样可以让执行器正确区分普通客户端请求与主节点复制命令。特别是复制命令不能再次被当作普通客户端写命令传播出去。

另外，InstallSnapshot() 不能简单地把快照内容逐条追加到现有数据库。它应该在临时状态中完成快照加载和校验，再整体替换本地数据集，避免全量同步失败后本地数据库只剩下半份数据。
4. ReplicationCheckpointStore：复制进度持久化
从节点不只需要在内存中保存复制 ID 和偏移量，还要考虑重启之后能否恢复同步位置。
class ReplicationCheckpointStore {
public:
    virtual ~ReplicationCheckpointStore() = default;

    // 加载上次保存的复制进度
    virtual bool Load(
        ReplicationCheckpoint& checkpoint
    ) = 0;

    // 保存复制进度
    virtual bool Save(
        const ReplicationCheckpoint& checkpoint
    ) = 0;

    // 清除复制进度
    virtual bool Clear() = 0;
};


这里的核心约束是：持久化的复制进度必须与对应的数据快照保持一致。

不能先把 offset 保存到磁盘，随后数据库数据还没来得及持久化就发生崩溃。否则重启后，从节点可能认为自己已经拥有某些数据变化，实际上数据库中却没有这些变化。

因此，工程上应该让复制检查点与 RDB 快照以一致的方式保存。普通情况下可以把复制元数据放进本地 RDB 的元信息中，由 RdbCodec 和 PersistenceManager 统一管理。

AOF 单独重放出来的数据是否能恢复到对应复制偏移量，也必须有明确的持久化协议，不能只根据本地 AOF 文件长度猜测主节点的 offset。
四、每个成员变量到底保存什么状态
这一部分比接口本身更重要。ReplicaNode 的成员不是随便放进去的，它们对应着复制过程中必须持续维护的信息。
成员	保存的实际状态	谁创建、谁修改
loop_	从节点网络事件所属的 EventLoop	构造时传入，整个生命周期不变
config_	上游主节点地址、超时、重连等配置	构造时传入，ChangeMaster 可更新
link_	到主节点的 TCP 连接对象	构造时创建，由 ReplicaNode 持有
applier_	本地数据库应用入口	外部创建，ReplicaNode 引用
checkpoint_store_	复制检查点的持久化入口	外部创建，ReplicaNode 引用
stream_parser_	网络收到但还没有完整解析的协议数据	网络回调追加，解析器消费
command_decoder_	RESP 请求到内部命令的转换逻辑	构造时创建，通常无状态
status_	当前复制流程处于哪个阶段	ReplicaNode 根据事件修改
master_replid_	当前已经确认的主节点复制历史 ID	握手或全量同步完成后更新
pending_replid_	正在进行的全量同步对应的新复制历史 ID	收到 FULLRESYNC 后设置，成功完成同步后提交
applied_offset_	已经成功应用的主节点复制流偏移量	每条命令成功应用后更新
full_sync_base_offset_	全量快照对应的主节点复制偏移量	收到 FULLRESYNC 响应时设置
replication_db_index_	当前复制命令执行所在的数据库编号	收到复制流中的 SELECT 命令后更新
snapshot_temp_path_	正在接收的快照临时文件路径	构造时由配置确定，使用过程中被写入
snapshot_received_	是否已经接收完完整快照	完整传输并校验成功后设置
stopping_	是否正在主动关闭复制连接	Start、Stop 控制
reconnect_attempts_	连续重连失败的次数	连接失败时递增，连接成功后清零
reconnect_timer_	下一次自动重连的定时任务	断线时创建，连接成功或停止时取消
ack_timer_	定期发送 ACK 的定时任务	正常连接后创建，断线或停止时取消
last_master_message_time_	最近一次收到主节点数据的时间	收到网络数据时更新

其中有三个成员需要重点理解。
1. 为什么既有 master_replid_，又有 pending_replid_？
假设从节点当前数据库是基于复制历史 A 同步的。

现在主节点返回：
+FULLRESYNC B 5000\r\n


表示这次全量同步将基于复制历史 B，快照对应的偏移量为 5000。

但快照还没有下载完成，本地数据库仍然是之前的旧数据。

此时如果立刻：
master_replid_ = "B";


就会让从节点的复制元数据与实际数据库内容不一致。

所以应该先：
pending_replid_ = "B";
full_sync_base_offset_ = 5000;


等快照成功接收、校验并加载后，再提交：
master_replid_ = pending_replid_;
applied_offset_ = full_sync_base_offset_;
pending_replid_.clear();


这样复制历史与数据集始终保持一致。
2. 为什么要有 applied_offset_，而不是 received_offset_？
假设主节点发送了三个命令：
SET key1 100
SET key2 200
SET key3 300


从节点已经收到三条命令，但只成功应用了前两条。

如果此时向主节点 ACK 已经接收的全部字节，就相当于告诉主节点：
这三条命令我都已经处理好了。

但实际上 key3 还没有写进本地数据库。

所以 ACK 必须依据 applied_offset_，而不能依据网络接收进度。

我建议你给 RespParser 增加一个接口，返回当前解析成功的数据到底消耗了多少字节：
RespParseStatus TryParse(
    RespValue& result,
    size_t& consumed_bytes
);


只有复制命令成功应用后，才更新：
applied_offset_ += consumed_bytes;


这有一个隐含前提：复制流的偏移量必须按照主节点发送的原始复制流字节计算，不能根据重新编码后的命令长度随意估算。

如果需要支持重连后精确恢复，这个字节边界必须在解析层保留下来。
3. 为什么需要 replication_db_index_？
假设主节点的复制流中有：
SELECT 0
SET key1 hello

SELECT 2
SET key2 world


第二条 SET 和第四条 SET 不能被从节点执行到同一个数据库。

因此，从节点需要持续知道当前复制流对应哪个数据库。

这个状态与普通客户端的 ClientSession::db_index_ 很相似，但它属于复制连接，不属于普通客户端会话。

五、ReplicaNode 的核心工作流程
1. 启动和握手
从节点启动时：
replica_node.Start();


内部流程：
1. 从 ReplicationCheckpointStore 读取上次保存的复制 ID 和 offset。
2. 通过 ReplicationLink 连接主节点。
3. 发送复制握手请求。
4. 完成 PING、REPLCONF 等必要的握手步骤。
5. 发送 PSYNC 请求，携带上次同步的复制 ID 和偏移量。
首次启动时没有可用的同步检查点，可以使用：
PSYNC ? -1


如果之前保存过检查点，则使用对应的复制 ID 和 offset。
2. 判断全量同步还是部分同步
主节点有两种主要响应。
部分同步
主节点返回 +CONTINUE

表示主节点保留着从节点需要的复制历史和缺失数据。

从节点直接接收缺失的命令流，按顺序应用到本地数据库，不必重新加载整个快照。


全量同步
主节点返回 +FULLRESYNC replid offset

表示需要完整快照。

从节点接收 RDB 文件，写入临时文件，校验后加载到本地数据库，再接着处理快照之后的命令流。


这两种方式是 Redis 复制协议的核心机制。
Docs+1

3. 全量同步
这一阶段的重点是保证快照和后续命令之间没有数据缺口。

假设主节点在开始生成快照时，数据处于偏移量 5000；快照生成期间，又产生了偏移量 5001 到 5300 的写操作。

那么从节点应当：
1. 接收代表偏移量 5000 的完整快照。
2. 将快照加载到本地数据库。
3. 再按顺序应用偏移量 5000 之后的增量命令。
4. 确认命令全部成功应用后进入 ONLINE。
主节点必须在生成快照期间保留后续的复制命令，否则快照完成时可能漏掉期间发生的数据变更。Redis 的全量同步流程也会在生成快照的同时缓存后续写命令。
Docs+1

4. 正常接收复制命令
当从节点处于 ONLINE 状态时：
主节点 TCP 字节
      ↓
stream_parser_
      ↓
RespValue
      ↓
CommandDecoder
      ↓
Command
      ↓
ReplicationApplier
      ↓
本地数据库
      ↓
更新 applied_offset_


必须按主节点发送的顺序应用命令。

如果其中一条命令应用失败，不能简单跳过它继续处理后面的命令。否则从节点数据集就可能与主节点发生永久性分歧。应该中断当前复制流，并根据检查点尝试重新同步；无法可靠恢复时要求全量同步。
5. 定期发送 ACK
从节点定期告诉主节点：
REPLCONF ACK <applied_offset>


主节点通过 ACK 知道从节点已经处理到哪个位置。Redis 使用异步复制，因此主节点不需要在每次客户端写操作时等待从节点完成应用。
Docs+1

6. 连接断开和自动重连
连接突然断开时：
- 取消 ACK 定时任务。
- 保留本地数据库。
- 保留最后成功应用的复制 ID 和 offset。
- 进入 RECONNECT_WAIT。
- 使用退避间隔再次连接。
重连后重新执行握手和 PSYNC。

如果主节点的 backlog 仍然包含缺失的部分，就进行部分同步；否则进行全量同步。

六、完整设计中还需要注意的三个问题
1. 大型 RDB 快照不能简单地当作普通字符串保存
前面提到的：
void ReceiveSnapshot(const RespValue& snapshot);


适合小型测试，但完整工程不应该把整个 RDB 快照一次性放进一个 std::string，再复制到临时文件。这样会额外占用大量内存。

建议把快照接收单独抽象出来：
class RdbTransferReceiver {
public:
    // 开始接收指定大小的快照
    bool Begin(uint64_t expected_size,
               const std::string& temp_path);

    // 将收到的一段快照数据写入临时文件
    bool WriteChunk(std::string_view data);

    // 检查长度、协议结束标记，并完成文件接收
    bool Finish();

    // 接收失败时清理临时文件
    void Abort();

private:
    int fd_ = -1;

    uint64_t expected_size_ = 0;

    uint64_t received_size_ = 0;

    std::string temp_path_;
};


同时，网络接收层需要一个 ReplicationStreamDecoder，负责在同一条 TCP 字节流中识别握手响应、RDB 长度头、RDB 数据块和后续 RESP 命令。它不能因为 RDB 数据中包含看似 RESP 前缀的字节，就把快照内容误判为命令。

因此，完整版本中我建议将 ReplicaNode 的：
RespParser stream_parser_;


替换为：
ReplicationStreamDecoder stream_decoder_;

RdbTransferReceiver rdb_receiver_;


ReplicationStreamDecoder 内部可以复用 RespParser，但它还需要处理 RDB 数据流的特殊边界。这样才能既支持大快照，也正确处理快照结束后紧跟着的复制命令。
2. ReplicaInfo 的接口返回值
前面定义了 GetInfo()，对应的信息结构如下：
struct ReplicaInfo {
    ReplicaStatus status;

    MasterEndpoint master;

    std::string replication_id;

    uint64_t applied_offset = 0;

    uint32_t reconnect_attempts = 0;

    bool link_up = false;

    muduo::Timestamp last_master_message_time;
};


它只是对当前复制状态的只读快照，供 INFO replication 等管理接口使用，不应该成为另一份需要独立维护的复制状态。
3. 从节点还需要处理普通客户端写请求的限制
如果采用 Redis 常见的只读从节点策略，从节点可以接受读请求，但普通客户端不能随意修改本地数据。

因此，普通的 CommandExecutor 需要知道当前服务器是否处于 Replica 模式，并在处理客户端写命令时执行相应限制。

但 ReplicationApplier 应该有专用权限：它应用的写操作来自主节点，不受普通客户端只读限制。

这两条执行路径必须区分：
普通客户端写命令
       ↓
检查当前是否为只读从节点
       ↓
拒绝写入

主节点复制命令
       ↓
ReplicationApplier
       ↓
允许应用



七、不要把它和主节点维护的从节点对象混淆
最后再强调一次命名区别。
类	属于哪一端	实际表示什么
ReplicaNode	从节点	当前 Redis 实例作为从节点时的复制管理对象
ReplicaConnection	主节点	主节点维护的某一个下游从节点连接
ReplicationManager	主节点	统一管理多个从节点连接、同步和复制数据
ReplicationBacklog	主节点	保存最近产生的复制流，用于部分同步
ReplicationLink	从节点	与上游主节点之间的网络连接
ReplicationApplier	从节点	将快照和复制命令应用到本地数据库

主节点一侧的 ReplicaConnection 通常还需要保存从节点连接状态、已经 ACK 的 offset、待发送的复制流位置，以及全量同步是否正在进行。这些属于另一类对象，不应塞进 ReplicaNode。

最终，ReplicaNode 的本质是一个复制状态机：它维护上游主节点是谁、自己同步到了哪里、当前处于什么同步阶段，并协调网络接收、快照安装和命令应用。

实现时最重要的三个不变量是：
1. applied_offset_ 只能推进到已经成功应用的数据位置。
2. 全量同步完成之前，不能将新的复制 ID 和快照基准 offset 正式提交。
3. 同一条复制流必须按顺序应用，不能跳过失败的命令。
这三个不变量决定了从节点的数据是否真的与主节点保持一致。
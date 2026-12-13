这次按你当前 MiniRedis 的设计目标，采用 RESP2，不把 RESP3 的 Map、Set、Boolean、Push 等类型混进来。

先明确一个设计原则：客户端和服务端不应该各自重新发明一套 RESP 解析、编码规则。双方使用同一套协议数据结构、解析器和编码器，只是调用方向不同。

客户端负责：
命令参数 → RESP 编码 → TCP 发送
TCP 接收 → RESP 解析 → 得到响应


服务端负责：
TCP 接收 → RESP 解析 → 命令解码 → 执行
执行结果 → RESP 编码 → TCP 发送


Redis 官方协议规定，客户端请求通常是由 Bulk String 组成的 RESP Array；服务端则根据命令返回相应的 RESP 类型。RESP 的 Bulk String 使用长度前缀，因此能够承载二进制数据。
Docs+1


我建议将设计分为三层：
第一层：双方共用的 RESP 协议核心

RespValue、RespParser、RespEncoder

客户端

RespClientCodec

RedisClient

负责请求编码、响应解析和网络收发。

服务端

CommandDecoder

ClientSession

负责请求解析、命令提取、响应编码和网络收发。



第二层：Redis 业务处理

Command、CommandExecutor、各命令处理器

第三层：持久化

AofWriter 复用 RESP 编码规则，把需要记录的命令编码成 RESP 字节写入文件。

下面逐个给出需要的类、接口和必须具备的功能。
一、双方共用的 RESP 协议核心
这三个类放在共同的协议模块中，例如：
src/
└── protocol/
    ├── resp_value.h
    ├── resp_parser.h
    ├── resp_encoder.h
    └── resp_limits.h


客户端和服务端都会使用它们，不需要分别实现一套。
1. RespValue：表示一份 RESP 数据
职责：在 C++ 内存中表示 RESP 协议里的数据。

注意，这个类不负责收发网络数据，也不负责解析字符串。它只是一个数据结构。

RESP2 有五种基本类型：Simple String、Error、Integer、Bulk String、Array。另外，Bulk String 和 Array 都有各自的 Null 表示。
Docs+2

enum class RespType {
    SIMPLE_STRING,
    ERROR,
    INTEGER,
    BULK_STRING,
    NULL_BULK_STRING,
    ARRAY,
    NULL_ARRAY
};

class RespValue {
public:
    // 创建不同类型的 RESP 数据
    static RespValue SimpleString(std::string value);
    static RespValue Error(std::string value);
    static RespValue Integer(int64_t value);
    static RespValue BulkString(std::string value);
    static RespValue NullBulkString();
    static RespValue Array(std::vector<RespValue> values);
    static RespValue NullArray();

    // 获取数据类型
    RespType Type() const noexcept;

    // 判断类型
    bool IsSimpleString() const noexcept;
    bool IsError() const noexcept;
    bool IsInteger() const noexcept;
    bool IsBulkString() const noexcept;
    bool IsNull() const noexcept;
    bool IsArray() const noexcept;

    // 获取内部数据
    const std::string& AsString() const;
    int64_t AsInteger() const;
    const std::vector<RespValue>& AsArray() const;

private:
    RespType type_;

    std::variant<
        std::monostate,
        std::string,
        int64_t,
        std::vector<RespValue>
    > value_;
};


这里最需要理解的是：为什么要有 RespValue？

假设服务器收到：
*3\r\n
$3\r\nSET\r\n
$3\r\nkey\r\n
$5\r\nhello\r\n


解析器应该把它变成一个内存对象：
RespValue：ARRAY
元素 0

RespValue：BULK_STRING

"SET"

元素 1

RespValue：BULK_STRING

"key"

元素 2

RespValue：BULK_STRING

"hello"


也就是说，一个 RespValue 可以包含其他 RespValue，所以它能表达嵌套数组。

特别注意三个区别：
- 空字符串 "" 不等于 Null Bulk String。
- 空数组 [] 不等于 Null Array。
- Error 不等于 Simple String，二者的协议类型不同。
这些差别不能丢掉，否则客户端可能无法正确理解服务端返回的数据。

2. RespParser：将字节解析为 RespValue
职责：按照 RESP2 协议规则，从一段连续字节中解析出一份完整的 RESP 数据。

它是解决 TCP 拆包、粘包问题的核心类。
enum class RespParseStatus {
    COMPLETE,
    NEED_MORE_DATA,
    PROTOCOL_ERROR
};

struct RespLimits {
    size_t max_bulk_string_length;
    size_t max_array_elements;
    size_t max_nesting_depth;
    size_t max_line_length;
    size_t max_buffered_bytes;
};

class RespParser {
public:
    explicit RespParser(
        RespLimits limits = DefaultLimits()
    );

    // 追加新收到的网络数据
    bool Feed(std::string_view data);

    // 尝试解析一条完整 RESP 数据
    RespParseStatus TryParse(RespValue& result);

    // 当前尚未解析的数据量
    size_t BufferedBytes() const noexcept;

    // 获取最近一次协议错误
    const std::string& LastError() const noexcept;

    // 清空解析状态
    void Reset();

    static RespLimits DefaultLimits();

private:
    // 根据第一个字节判断 RESP 类型
    RespParseStatus ParseValue(
        size_t& cursor,
        RespValue& result,
        size_t depth
    );

    // 解析各类型
    RespParseStatus ParseSimpleString(
        size_t& cursor,
        RespValue& result
    );

    RespParseStatus ParseError(
        size_t& cursor,
        RespValue& result
    );

    RespParseStatus ParseInteger(
        size_t& cursor,
        RespValue& result
    );

    RespParseStatus ParseBulkString(
        size_t& cursor,
        RespValue& result
    );

    RespParseStatus ParseArray(
        size_t& cursor,
        RespValue& result,
        size_t depth
    );

    // 查找并读取 CRLF 结尾的协议行
    RespParseStatus ReadLine(
        size_t& cursor,
        std::string_view& line
    );

    // 清理已经成功消费的数据
    void CompactBuffer();

private:
    RespLimits limits_;

    // 保存 TCP 接收到的原始字节
    std::string buffer_;

    // 已经成功解析并消费到的位置
    size_t read_pos_ = 0;

    // 最近一次错误信息
    std::string last_error_;
};


这里有四个必须实现的功能。

第一，增量接收。

Feed() 每次只负责追加网络数据，不要求数据恰好是一条完整 RESP。

比如第一次收到：
*3\r\n$3\r\nS


第二次收到：
ET\r\n$3\r\nkey\r\n$5\r\nhello\r\n


解析器必须保留第一次的数据，再追加第二次的数据。

第二，识别所有 RESP2 类型。

解析器必须识别：
前缀	解析内容
+	Simple String
-	Error
:	Integer
$	Bulk String
*	Array

同时需要处理 Null Bulk String 和 Null Array。

第三，支持嵌套和二进制数据。

例如数组内部还可以有数组：
*2\r\n
*2\r\n
$3\r\nGET\r\n
$3\r\nkey\r\n
:100\r\n


此外，Bulk String 的内容不能通过查找下一个 \r\n 来判断结束位置，必须依据其长度读取。否则二进制内容中出现 CRLF 就会解析错误。

第四，正确处理解析边界。

这是最关键的实现要求：
- 数据不完整：不能丢弃已经收到的半截数据。
- 解析成功：才正式提交消费位置。
- 协议非法：返回错误，不要继续把错误数据当成下一条命令。
- 一次收到多条 RESP：可以连续调用 TryParse()，每次只取一条。
- 限制字符串长度、数组元素个数、递归深度和缓冲区大小，避免异常输入造成过量内存消耗或递归过深。
其中 read_pos_ 是核心状态：它表示缓冲区中已经被完整解析并消费的前缀长度。

3. RespEncoder：将 RespValue 编码为 RESP 字节
职责：把内存里的 RESP 数据结构编码成符合 RESP2 格式的字节序列。
class RespEncoder {
public:
    // 将任意 RESP2 数据编码为字节
    static std::string Encode(const RespValue& value);

    // 将命令参数编码成 RESP 命令数组
    // argv[0] 是命令名称，后面是命令参数
    static std::string EncodeCommand(
        const std::vector<std::string>& argv
    );

private:
    static void EncodeValue(
        const RespValue& value,
        std::string& output,
        size_t depth
    );

    static void EncodeSimpleString(
        std::string_view value,
        std::string& output
    );

    static void EncodeError(
        std::string_view value,
        std::string& output
    );

    static void EncodeInteger(
        int64_t value,
        std::string& output
    );

    static void EncodeBulkString(
        std::string_view value,
        std::string& output
    );

    static void EncodeArray(
        const std::vector<RespValue>& values,
        std::string& output,
        size_t depth
    );
};


必须实现的功能：

第一，支持所有 RESP2 类型的编码。

例如：
RespValue::SimpleString("OK")


编码成：
+OK\r\n


RespValue::Integer(100)


编码成：
:100\r\n


RespValue::BulkString("hello")


编码成：
$5\r\nhello\r\n


第二，支持二进制安全。

Bulk String 的长度按字节计算，而不是按字符数计算。

第三，支持嵌套数组。

如果数组内部还有数组，需要递归编码。

第四，区分 Null、空字符串和空数组。

例如：
$-1\r\n


代表 Null Bulk String；
$0\r\n\r\n


代表空 Bulk String；
*0\r\n


代表空数组。

第五，命令编码。

客户端发命令时，不能将参数用空格拼成一行，而应该使用：
std::vector<std::string> argv = {
    "SET",
    "key",
    "hello"
};

std::string data = RespEncoder::EncodeCommand(argv);


生成：
*3\r\n
$3\r\nSET\r\n
$3\r\nkey\r\n
$5\r\nhello\r\n


这一接口后面也可以供 AOF 使用。

二、客户端需要的类和接口
现在看客户端。

假设你要写一个 MiniRedis 客户端，让其他 C++ 程序能够连接你的 Redis 服务器并执行命令。

客户端有两个独立的任务：
1. 把自己的命令编码成 RESP，发给服务器。
2. 接收服务器返回的 RESP 数据，解析成自己可以使用的对象。
4. RespClientCodec：客户端 RESP 编解码适配器
这个类是客户端对共用协议核心的封装。

它不负责建立 TCP 连接，也不负责实际的网络发送。
class RespClientCodec {
public:
    RespClientCodec() = default;

    // 将命令编码成 RESP 字节
    std::string EncodeCommand(
        const std::vector<std::string>& argv
    ) const;

    // 接收从服务器读取的字节
    bool FeedReceivedBytes(std::string_view data);

    // 尝试解析一条服务器响应
    RespParseStatus TryReadReply(RespValue& reply);

    // 当前缓存的未解析数据量
    size_t BufferedBytes() const noexcept;

    // 重置解析状态
    void Reset();

private:
    // 解析服务器响应
    RespParser reply_parser_;
};


这里有个值得注意的地方：

客户端发送请求时使用 RespEncoder，接收响应时使用 RespParser。

为什么？

因为客户端发出的数据方向和收到的数据方向正好相反。

举例：
客户端发送：
SET key hello
      ↓
RESP Encoder
      ↓
RESP 字节
      ↓
TCP


服务器返回：
TCP
 ↓
RESP 字节
 ↓
RESP Parser
 ↓
RespValue


服务器返回的内容不一定是字符串。

例如：
GET missing_key


服务器可能返回 Null Bulk String。
EXISTS key


服务器可能返回 Integer。
LRANGE list 0 -1


服务器可能返回 Array。

所以客户端不能只设计一个 ReadString()，而是应该能够接收任意 RESP2 类型，再由调用者根据响应类型处理。
5. RedisClient：客户端网络连接类
这个类才真正负责与服务器建立 TCP 连接和收发数据。

RESP 只规定字节应该如何组织，不负责建立连接。
class RedisClient {
public:
    RedisClient();
    ~RedisClient();

    // 建立连接
    bool Connect(
        const std::string& host,
        uint16_t port
    );

    // 断开连接
    void Disconnect();

    // 是否已连接
    bool IsConnected() const noexcept;

    // 发送一条命令
    bool SendCommand(
        const std::vector<std::string>& argv
    );

    // 读取一条响应
    bool ReadReply(RespValue& reply);

    // 同步执行：发送命令并等待响应
    bool Execute(
        const std::vector<std::string>& argv,
        RespValue& reply
    );

    // 发送多条命令，不立即等待每条响应
    bool SendPipeline(
        const std::vector<std::vector<std::string>>& commands
    );

    // 按顺序读取 Pipeline 的响应
    bool ReadPipelineReplies(
        size_t count,
        std::vector<RespValue>& replies
    );

private:
    // TCP 连接
    int socket_fd_ = -1;

    // RESP 编解码
    RespClientCodec codec_;

    // 发送缓冲区及其已发送位置
    std::string send_buffer_;
    size_t send_offset_ = 0;
};


这个类必须具备这些功能：

建立连接和断开连接。 管理 TCP Socket 的生命周期，连接失败、连接关闭、网络错误都必须有明确处理。

完整发送。 不能假设一次 send() 就能发送全部数据。可能只发送了部分字节，因此要维护发送位置，直到全部写完或者发生错误。

持续接收。 一次 recv() 可能得到半条响应，也可能同时包含多条响应。因此收到数据后必须交给 RespClientCodec，循环解析已经完整的响应。

支持 Pipeline。 Redis 支持客户端在等待前一条响应之前，连续发送多条命令。服务器按顺序返回响应，客户端也需要按顺序读取。
GitHub


这里有个重要设计边界：RedisClient 管网络连接，RespClientCodec 管协议编码与解析。不要把 RESP 的解析逻辑写进 recv() 里面。

三、服务端需要的类和接口
服务端与客户端的职责刚好反过来。

服务端不是直接把收到的 RESP 数组交给命令执行器，而是需要把网络协议数据转换成 MiniRedis 内部的命令对象。

这个过程包含：
TCP 字节
   ↓
RespParser
   ↓
RespValue
   ↓
CommandDecoder
   ↓
Command
   ↓
CommandExecutor


6. Command：服务端内部命令对象
你之前讨论过这个类，我把接口放在这里统一一下。

职责：保存已经从 RESP 请求中提取出来的命令名称和参数。
class Command {
public:
    Command() = default;

    Command(
        std::string name,
        std::vector<std::string> args
    );

    // 命令名称
    const std::string& Name() const noexcept;

    // 参数集合，不包含命令名称
    const std::vector<std::string>& Args() const noexcept;

    // 参数数量
    size_t ArgCount() const noexcept;

    // 获取指定参数
    const std::string& Arg(size_t index) const;

private:
    // 统一转换为大写的命令名称
    std::string name_;

    // 原始参数内容，保持二进制安全
    std::vector<std::string> args_;
};


例如：
Command command(
    "SET",
    {"key", "hello"}
);


它就表示一条已经完成协议解析的内部命令。

需要强调：这里不再保存 RESP 的 $3、*3、\r\n 等协议标记。

这些信息已经完成了它们的任务。
7. CommandDecoder：把 RespValue 转换为 Command
这是服务端独有的一个关键类。
enum class CommandDecodeStatus {
    SUCCESS,
    INVALID_REQUEST
};

class CommandDecoder {
public:
    CommandDecoder() = default;

    // 将 RESP 请求转换为内部命令
    CommandDecodeStatus Decode(
        const RespValue& request,
        Command& command,
        std::string& error
    ) const;

private:
    // 检查请求是否是合法的命令数组
    bool ValidateRequest(
        const RespValue& request,
        std::string& error
    ) const;

    // 提取一个 Bulk String
    bool ExtractBulkString(
        const RespValue& value,
        std::string& result
    ) const;

    // 规范化命令名称
    std::string NormalizeCommandName(
        std::string_view name
    ) const;
};


它必须执行以下工作：

第一，检查顶层 RESP 类型。

客户端发送的正常命令请求应该是 Array，而不是一个 Integer、Error 或 Simple String。

第二，检查 Array 内的元素。

命令请求中的元素应该是 Bulk String。

例如：
*3
$3 SET
$3 key
$5 hello


这里有三个 Bulk String，符合要求。

第三，提取命令名称和参数。

第一个元素作为命令名称，后面的元素作为参数。

第四，规范化命令名称。

例如：
set
Set
SET


统一变成：
SET


但是参数内容不能随便改动。比如 Redis 的 key、value 是否区分大小写，是由具体命令的数据语义决定的。

第五，处理无效请求。

例如收到空数组：
*0\r\n


就不能生成一个合法的 Command。

这里还有一个职责边界：

CommandDecoder 只检查协议请求的结构，不负责检查 SET 是否缺少参数。

参数个数、参数含义、命令是否存在，应该由后续命令注册表和执行器负责。

8. ClientSession：服务端的客户端会话
这个类代表与服务器建立的一条客户端连接。

你不能把 RespParser 做成全局唯一的对象，因为每条 TCP 连接收到的数据都不一样。

例如：
- 客户端 A 发来 SET a 1。
- 客户端 B 发来 GET b。
两个客户端的网络数据不能放进同一个解析缓冲区。

所以每个 ClientSession 都需要拥有自己的 RespParser。
class ClientSession {
public:
    explicit ClientSession(
        muduo::net::TcpConnectionPtr connection
    );

    // 处理本次收到的网络数据
    void OnMessage(
        std::string_view data
    );

    // 尝试处理缓冲区中所有完整请求
    void ProcessRequests();

    // 将 RESP 响应编码后发送
    void SendReply(const RespValue& reply);

    // 连接关闭
    void OnDisconnected();

private:
    // TCP 连接
    muduo::net::TcpConnectionPtr connection_;

    // 当前客户端独立的 RESP 解析器
    RespParser request_parser_;

    // 将 RESP 请求转换成 Command
    CommandDecoder command_decoder_;

    // 当前客户端选择的数据库
    int db_index_ = 0;

    // 当前会话是否已经关闭
    bool closed_ = false;
};


这里逐个解释关键成员变量。

connection_： 当前客户端对应的 TCP 连接。由网络服务器创建或管理，ClientSession 通过它接收客户端数据并发送响应。它的生命周期跟当前连接会话相关。

request_parser_： 当前客户端独有的解析器，负责保存该连接收到但尚未完整解析的 RESP 字节。每次网络回调都会向它追加数据，解析成功后消费对应的字节。

command_decoder_： 把解析器输出的 RespValue 转成内部 Command。它本身不需要保存当前连接的字节状态，因此可以保持无状态。

db_index_： 当前客户端选择的数据库编号。例如客户端执行 SELECT 2 后，后续请求就在 DB 2 中执行。这个状态属于会话，而不属于某条普通命令。

closed_： 标识会话是否已经关闭，防止断开连接后还继续处理或发送数据。

这个类是服务端网络接收逻辑和命令执行逻辑之间的连接点。
ClientSession 的完整处理过程
当网络层调用 OnMessage() 时：
1. 把收到的字节交给 request_parser_.Feed()。
2. 循环调用 TryParse()。
3. 每解析出一条完整 RespValue，交给 CommandDecoder。
4. 解码成功后，交给 CommandExecutor 执行。
5. 得到执行结果 RespValue。
6. 使用 RespEncoder 编码。
7. 通过 connection_ 发送。
伪代码大致是：
void ClientSession::ProcessRequests() {
    while (true) {
        RespValue request;

        auto status = request_parser_.TryParse(request);

        if (status == RespParseStatus::NEED_MORE_DATA) {
            break;
        }

        if (status == RespParseStatus::PROTOCOL_ERROR) {
            // 返回协议错误或关闭连接
            break;
        }

        Command command;
        std::string error;

        auto decode_status =
            command_decoder_.Decode(request, command, error);

        if (decode_status != CommandDecodeStatus::SUCCESS) {
            SendReply(RespValue::Error(error));
            continue;
        }

        // 将 command 交给命令执行器
        // 执行后获得 RespValue 响应
        // 再调用 SendReply()
    }
}


这段只是展示各个组件之间的调用关系，并不是要求你现在直接照抄实现。

实际使用 Muduo 时，发送缓冲和部分写入由 TcpConnection 的输出缓冲机制处理；不要在 RespEncoder 中重复实现网络发送。

四、RESP 与 AOF 的关系
这部分和你最初的问题直接相关。

你之前强调的是：AOF 不想直接把客户端发送过来的原始字符串保存下来，而是把解析、处理后的命令保存下来。

这个方向是对的。

不过需要把概念再精确一点：

AOF 中存储的是重新编码后的 RESP 命令字节，不是 C++ Command 对象，也不是最初收到的网络字节。

例如客户端最初发送：
set key hello


解析并规范化后，内部得到：
Command command("SET", {"key", "hello"});


经过执行器判断，需要写入 AOF 后，将命令重新编码：
*3\r\n
$3\r\nSET\r\n
$3\r\nkey\r\n
$5\r\nhello\r\n


再写入文件。

因此 AofWriter 应该复用 RespEncoder 的命令编码能力：
class AofWriter {
public:
    // 将需要持久化的命令追加到 AOF
    bool AppendCommand(const Command& command);

    // 刷新文件缓冲区
    bool Flush();

    // 打开 AOF
    bool Open(const std::string& path);

    // 关闭 AOF
    void Close();

private:
    // AOF 文件
    int fd_ = -1;

    // 文件写入缓冲区
    std::string write_buffer_;
};


AppendCommand() 内部把 Command 转换为参数数组，再通过 RespEncoder::EncodeCommand() 编码为 RESP 字节。

另外，AOF 还需要考虑数据库切换：不同数据库中的命令不能在重放时全部执行到同一个数据库中。因此要记录必要的 SELECT 命令。

还有一个重要细节：不是所有客户端收到的命令都必须原样进入 AOF。比如只读命令不需要记录，某些依赖相对时间的命令还需要转成可以确定性重放的形式。这属于命令传播和持久化策略，而不是 RESP 编码器的职责。

五、最终类结构汇总
这是我建议你在 MiniRedis 中落实的类结构。
公共协议模块
RespValue

表达一份内存中的 RESP2 数据。

RespParser

RESP 字节 → RespValue，负责增量解析。


RespEncoder

RespValue / 命令参数 → RESP 字节。




客户端模块
RespClientCodec

组合请求编码与响应解析。

RedisClient

TCP 连接、发送、接收、Pipeline。


服务端模块
CommandDecoder

RespValue → Command，检查请求结构。

Command

保存命令名称与参数。

ClientSession

每个客户端连接独立的解析状态和会话状态。


业务与持久化模块
CommandExecutor

执行命令并产生 RespValue 响应。


AofWriter

将需要持久化的命令编码后写入文件。




六、必须具备的功能清单
下面这张表可以作为你实现时的验收标准。
类	必须具备的功能
RespValue	表示所有 RESP2 类型；支持嵌套数组；区分空值、空字符串、空数组
RespParser	增量解析；处理半包和粘包；解析所有 RESP2 类型；二进制安全；协议错误检测；资源限制
RespEncoder	编码所有 RESP2 类型；支持嵌套数组；二进制安全；编码命令数组
RespClientCodec	编码客户端请求；累积服务器响应字节；逐条解析响应
RedisClient	连接管理；完整发送；持续接收；同步请求响应；Pipeline
CommandDecoder	检查请求格式；提取命令名称和参数；规范化命令名称
Command	保存规范化命令名称和原始参数
ClientSession	每连接独立解析器；连续处理多条命令；会话数据库状态；编码并发送响应
AofWriter	将需要持久化的命令重新编码成 RESP；写入和刷新文件

有两项兼容性边界也要记住：
- 这套设计覆盖 RESP2。若以后要兼容协商 RESP3 的客户端，需要扩展 RespValue、RespParser 和 RespEncoder，支持 RESP3 新增类型。
- Redis 还支持用于 Telnet 等场景的 Inline Command 格式。这是额外的请求输入形式，不是上述 RESP 数组请求的必要组成部分。要兼容它，可以独立增加 InlineCommandParser，不要把空格切分逻辑混入 RespParser。
  Docs+1
七、我建议你的实现顺序
不要从 RedisClient 或 ClientSession 开始写。那样会同时碰到 TCP、协议、命令和业务执行，容易把问题混在一起。

按依赖关系实现：
1. RespValue：先让内存能够表达 RESP2 数据。
2. RespEncoder：先把内存对象转换成正确的 RESP 字节。
3. RespParser：再把 RESP 字节还原成内存对象，测试半包、粘包和嵌套数组。
4. Command 和 CommandDecoder：让服务端能够理解客户端请求。
5. RespClientCodec：组合客户端编码和响应解析。
6. ClientSession：接入 Muduo 的网络回调。
7. RedisClient：最后实现对外客户端连接和 Pipeline。
你现在最应该先完成的是 RespValue、RespParser、RespEncoder 这三个公共类。 因为它们构成了整个 MiniRedis 客户端和服务端共同依赖的协议核心。完成这三个类之后，客户端和服务端的工作就不再是重新研究 RESP，而是使用已经完成的协议能力。
#include <string>
#include <vector>
#include <variant>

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
    static RespValue SimpleString(std::string value){
        RespValue v;
        v.value_.emplace<std::string>(std::move(value));
        return v;
    }

    static RespValue Error(std::string value);
    
    static RespValue Integer(int64_t value);
    
    static RespValue BulkString(std::string value);
    
    static RespValue NullBulkString();
    
    static RespValue Array(std::vector<RespValue> values);
    
    static RespValue NullArray();

    // 获取数据类型
    RespType Type() const noexcept{
        return type_;
    }

    // 判断类型
    bool IsSimpleString() const noexcept{
        return type_==RespType::SIMPLE_STRING;
    }
    bool IsError() const noexcept{
        return type_==RespType::ERROR;
    }
    bool IsInteger() const noexcept{
        return type_==RespType::INTEGER;
    }
    bool IsBulkString() const noexcept{
        return type_==RespType::BULK_STRING;
    }
    bool IsNull() const noexcept{
        return type_==RespType::NULL_ARRAY||type_==RespType::NULL_BULK_STRING;
    }
    bool IsArray() const noexcept{
        return type_==RespType::ARRAY;
    }

    // 获取内部数据
    const std::string& AsString() const{

    }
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
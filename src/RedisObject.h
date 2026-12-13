#include <ctime>
#include <optional>
#include <variant>
#include "RedisObj/HashValue.h"
#include "RedisObj/ListValue.h"
#include "RedisObj/SetValue.h"
#include "RedisObj/StringValue.h"
#include "RedisObj/ZSetValue.h"

enum class RedisType {
    STRING,
    LIST,
    HASH,
    SET,
    ZSET
};

//一个Redis的最基础的数据对象
class RedisObject{
public:
    RedisObject()=default;

    explicit RedisObject(StringValue val):value_(std::move(val)){}
    explicit RedisObject(SetValue val):value_(std::move(val)){}
    explicit RedisObject(ZSetValue val):value_(std::move(val)){}

    bool hasExpire() const{
        return expire_.has_value();
    }

    time_t expireValue() const{
        return *expire_;
    }

    RedisType type()const{
        switch(value_.index()){
            case 0:return RedisType::STRING;
            case 1:return RedisType::LIST;
            case 2:return RedisType::HASH;
            case 3:return RedisType::SET;
            default:return RedisType::ZSET;
        }
    }

    template <typename T>
    T* asIf(){
        return std::get_if<T>(&value_);
    }

private:
    std::optional<time_t> expire_;//限时数据
    std::variant<
        StringValue,
        ListValue,
        HashValue,
        SetValue,
        ZSetValue
    > value_;
};

// class RedisObject {
// public:
//     RedisObject();

//     explicit RedisObject(StringValue value);
//     explicit RedisObject(ListValue value);
//     explicit RedisObject(HashValue value);
//     explicit RedisObject(SetValue value);
//     explicit RedisObject(ZSetValue value);

//     // 获取当前对象类型
//     RedisObjectType Type() const;

//     // 类型安全地获取内部数据
//     template<typename T>
//     T* GetIf() {
//         return std::get_if<T>(&value_);
//     }

//     template<typename T>
//     const T* GetIf() const {
//         return std::get_if<T>(&value_);
//     }

//     // 估算当前对象的内存占用
//     size_t ApproximateMemoryUsage() const;

// private:
//     // 五种类型中只能保存一种
//     std::variant<
//         StringValue,
//         ListValue,
//         HashValue,
//         SetValue,
//         ZSetValue
//     > value_;
// };
#include <cstddef>
#include <string>
#include <algorithm>
#include <charconv>

//管理字符串类型的value
class StringValue{
public:
    StringValue() = default;
    explicit StringValue(std::string value):data_(std::move(value)){}

    // 获取字符串
    const std::string& Get() const{
        return data_;
    }

    // 替换字符串
    void Set(const std::string& value){
        data_=value;
    }

    // 追加字符串
    size_t Append(std::string_view value){
        if(!value.empty()){
            data_.append(value.data(),value.size());
            return data_.size();
        }
        return 0;
    }

    // 获取长度
    size_t Size() const{
        return data_.size();
    }

    // 是否为空
    bool Empty() const{
        return data_.empty();
    }

    // 尝试解析整数
    bool TryGetInt64(int64_t& result) const{
        int64_t val;
        const char* begin=data_.data();
        const char* end=data_.data()+data_.size();
        auto [ptr,ec]=std::from_chars(begin,end,val,10);
        if(ec!=std::errc{}||ptr!=end){
            return false;
        }

        result=val;
        return true;
    }

    // 估算内存占用
    size_t ApproximateMemoryUsage() const{
        
    }

private:
    std::string data_;
};
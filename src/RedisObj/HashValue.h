#include <unordered_map>
#include <string>
#include <cstddef>
#include <vector>
#include <functional>

class HashValue {
public:
    HashValue() = default;

    // 设置或修改字段
    bool SetField(const std::string& field,const std::string& value){
        auto it=fields_.find(field);
        if(it==fields_.end()){
            fields_.emplace(field,value);
            return true;
        }

        it->second=value;
        return true;
    }

    // 获取字段
    std::optional<std::string> GetField(const std::string& field) const{
        auto it=fields_.find(field);
        if(it==fields_.end()){
            return std::nullopt;
        }

        return it->second;
    }

    // 删除字段
    bool DeleteField(const std::string& field){
        auto it=fields_.find(field);
        if(it==fields_.end()){
            return false;
        }

        fields_.erase(it);
        return true;
    }

    // 批量删除字段
    size_t DeleteFields(const std::vector<std::string>& fields){
        size_t cnt=0;
        for(const auto& s:fields){
            auto it=fields_.find(s);
            if(it!=fields_.end()){
                fields_.erase(it);
                ++cnt;
            }
        }

        return cnt;
    }

    // 判断字段是否存在
    bool ContainsField(const std::string& field) const{
        auto it=fields_.find(field);
        if(it==fields_.end()){
            return false;
        }

        return true;
    }

    // 获取字段数量
    size_t Size() const{
        return fields_.size();
    }

    bool Empty() const{
        return fields_.empty();
    }

    void Clear(){
        fields_.clear();
    }

    // 获取所有字段
    std::vector<std::string> getAllFields() const{
        std::vector<std::string> ret;
        for(const auto& [k,_]:fields_){
            ret.emplace_back(k);
        }

        return ret;
    }

    // 获取所有值
    std::vector<std::string> getAllValues() const{
        std::vector<std::string> ret;
        for(const auto& [_,v]:fields_){
            ret.emplace_back(v);
        }

        return ret;
    }

    // 获取所有字段和值
    std::vector<std::pair<std::string, std::string>> GetAll() const{
        std::vector<std::pair<std::string, std::string>> ret;
        for(const auto& [k,v]:fields_){
            ret.emplace_back(std::make_pair(k,v));
        }

        return ret;
    }

    // 遍历所有字段
    void ForEach(
        const std::function<void(const std::string&,const std::string&)>& callback) const
    {
            
    }

    size_t ApproximateMemoryUsage() const;

private:
    // Field -> Value
    std::unordered_map<std::string, std::string> fields_;
};
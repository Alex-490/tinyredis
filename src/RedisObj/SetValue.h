#include <string>
#include <cstddef>
#include <vector>
#include <unordered_set>
#include <functional>

class SetValue {
public:
    SetValue() = default;
    SetValue(const std::unordered_set<std::string>& members){
        members_=std::move(members);
    }

    // 添加成员
    bool Add(const std::string& member){
        auto it=members_.find(member);
        if(it!=members_.end()){
            return false;
        }

        members_.emplace(member);
        return true;
    }

    // 批量添加成员，返回新增数量
    size_t AddMembers(const std::vector<std::string>& members){
        size_t cnt=0;
        for(const auto& s:members_){
            auto it=members_.find(s);
            if(it==members_.end()){
                members_.emplace(s);
                ++cnt;
            }
        }

        return cnt;
    }

    // 删除成员
    bool Remove(const std::string& member){
        auto it=members_.find(member);
        if(it==members_.end()){
            return false;
        }
        
        members_.erase(it);
        return true;
    }

    // 批量删除成员，返回删除数量
    size_t RemoveMembers(const std::vector<std::string>& members){
        size_t cnt=0;
        for(const auto& s:members_){
            auto it=members_.find(s);
            if(it!=members_.end()){
                members_.erase(it);
                ++cnt;
            }
        }

        return cnt;
    }

    // 判断成员是否存在
    bool Contains(const std::string& member) const{
        auto it=members_.find(member);
        if(it!=members_.end()){
            return true;
        }

        return false;
    }

    // 获取所有成员
    std::vector<std::string> Members() const{
        std::vector<std::string> ret;
        for(const auto& s:members_){
            ret.emplace_back(s);
        }

        return ret;
    }

    // 集合运算
    //并集
    SetValue Union(const SetValue& other) const{
        std::unordered_set<std::string> ret;
        
        auto it=members_.begin();
        while(it!=members_.end()){
            if(ret.find(*it)==ret.end()){
                ret.emplace(*it);
                ++it;
            }
        }

        std::vector<std::string> vet=other.Members();
        for(const auto& s:vet){
            if(ret.find(s)==ret.end()){
                ret.emplace(std::move(s));
            }
        }

        return SetValue{ret};
    }

    //交集
    SetValue Intersect(const SetValue& other) const{
        std::unordered_set<std::string> ret;

        std::vector<std::string> vet=other.Members();
        for(const auto& s:vet){
            if(members_.find(s)!=members_.end()){
                ret.emplace(std::move(s));
            }
        }

        return SetValue{ret};
    }

    //差集
    SetValue Difference(const SetValue& other) const{
        std::unordered_set<std::string> ret,tmp;

        //先找交集
        std::vector<std::string> vet=other.Members();
        for(const auto& s:vet){
            if(members_.find(s)!=members_.end()){
                tmp.emplace(std::move(s));
            }
        }

        for(const auto& s:vet){
            if(tmp.find(s)==tmp.end()){
                ret.emplace(std::move(s));
            }
        }

        for(const auto& s:members_){
            if(tmp.find(s)==tmp.end()){
                ret.emplace(std::move(s));
            }
        }

        return SetValue{ret};
    }

    // 获取成员数量
    size_t Size() const{
        return members_.size();
    }

    bool Empty() const{
        return members_.empty();
    }

    void Clear(){
        members_.clear();
    }

    // 遍历成员
    void ForEach(const std::function<void(const std::string&)>& callback) const{

    }

    size_t ApproximateMemoryUsage() const{
        
    }

private:
    // 保存不重复的集合成员
    std::unordered_set<std::string> members_;
};
#include <string>
#include <optional>
#include <vector>
#include <unordered_map>
#include <functional>
#include <set>

/*
每个元素都同时拥有一个唯一字符串成员（member）和一个浮点数分数（score）；
既要能按 member 快速查分数/更新分数/删成员，又要能按 score 有序遍历和做范围查询。
*/

struct ZSetEntry {
    ZSetEntry(double _score,const std::string& _member):score(_score),member(_member){}
    double score;
    std::string member;
};

//先按分数排序再按字典序排序
struct ZSetEntryCompare {
    bool operator()(const ZSetEntry& lhs,const ZSetEntry& rhs) const {
        if(lhs.score<rhs.score){
            return true;
        }

        if(lhs.score>rhs.score){
            return false;
        }

        return lhs.member < rhs.member;
    }
};

enum class ZAddResult {
    ADDED,
    UPDATED,
    UNCHANGED
};

class ZSetValue {
public:
    ZSetValue() = default;

    // 添加成员或修改分数
    ZAddResult AddOrUpdate(const std::string& member,double score){
        auto it=scores_.find(member);
        if(it==scores_.end()){
            scores_.emplace(member,score);
            ordered_.emplace(ZSetEntry{score,member});
            return ZAddResult::ADDED;
        }

        //更新scores_
        it->second=score;
        //更新ordered_
        auto it2=ordered_.find(ZSetEntry{it->second,it->first});
        ordered_.erase(it2);
        ordered_.emplace(ZSetEntry{score,it->first});
        
        return ZAddResult::UPDATED;
    }

    // 删除成员
    bool Remove(const std::string& member){
        auto it=scores_.find(member);
        if(it==scores_.end()){
            return false;
        }

        //这里一定能找到么
        auto it2=ordered_.find(ZSetEntry{it->second,it->first});
        ordered_.erase(it2);
        scores_.erase(it);
        return true;
    }

    // 根据成员获取分数
    std::optional<double> Score(const std::string& member) const{
        auto it=scores_.find(member);
        if(it==scores_.end()){
            return std::nullopt;
        }
        return it->second;
    }

    // 根据成员判断是否存在
    bool Contains(const std::string& member) const{
        auto it=scores_.find(member);
        if(it==scores_.end()){
            return false;
        }
        return true;
    }

    // 增加成员分数
    std::optional<double> IncrementBy(const std::string& member,double increment){
        auto it=scores_.find(member);
        if(it==scores_.end()){
            return std::nullopt;
        }

        it->second+=increment;
        return it->second;
    }

    // 根据排名查询成员，排名从 0 开始
    std::optional<size_t> Rank(const std::string& member,bool reverse = false) const{
        auto it=ordered_.begin();
        size_t cnt=0;
        while(it!=ordered_.end()&&it->member!=member){
            ++it;
            ++cnt;
        }
        if(it->member!=member){
            return std::nullopt;
        }

        return cnt;
    }

    // 根据排名范围获取元素，范围包含两端
    std::vector<ZSetEntry> RangeByRank(
        int64_t start,
        int64_t stop,
        bool reverse = false
    ) const{
        std::vector<ZSetEntry> ret;
        int cnt=0;
        auto it=ordered_.begin();
        while(it!=ordered_.end()&&cnt!=start){
            ++it;
            ++cnt;
        }

        while(it!=ordered_.end()&&cnt!=stop){
            ret.push_back(*it);
            ++it;
            ++cnt;
        }

        return ret;
    }

    // 根据分数范围获取元素
    std::vector<ZSetEntry> RangeByScore(
        double min_score,
        double max_score,
        bool reverse = false,
        size_t offset = 0,
        std::optional<size_t> count = std::nullopt
    ) const{
        std::vector<ZSetEntry> ret;
        int cnt=0;
        auto it=ordered_.begin();
        while(it!=ordered_.end()&&it->score<min_score){
            ++it;
        }

        while(it!=ordered_.end()&&it->score<=max_score){
            ret.push_back(*it);
            ++it;
        }

        return ret;
    }

    // 统计分数范围内的成员数量
    size_t CountByScore(
        double min_score,
        double max_score
    ) const{
        size_t cnt=0;
        auto it=ordered_.begin();
        while(it!=ordered_.end()&&it->score<min_score){
            ++it;
        }
        while(it!=ordered_.end()&&it->score<=max_score){
            ++cnt;
            ++it;
        }

        return cnt;
    }

    // 获取最低分成员
    std::optional<ZSetEntry> PopMin(){
        if(ordered_.empty())    return std::nullopt;
        
        auto it=ordered_.begin();
        return *it;
    }

    // 获取最高分成员
    std::optional<ZSetEntry> PopMax(){
        if(ordered_.empty())    return std::nullopt;
        
        auto it=ordered_.end();
        --it;
        return *it;
    }

    size_t Size() const{
        return scores_.size();
    }

    bool Empty() const{
        return scores_.empty();
    }

    void Clear(){
        scores_.clear();
        ordered_.clear();
    }

    // 按照排序顺序遍历
    void ForEach(
        const std::function<void(const ZSetEntry&)>& callback,
        bool reverse = false
    ) const{

    }

    size_t ApproximateMemoryUsage() const;

private:
    // Member -> Score
    std::unordered_map<std::string, double> scores_;

    // 按照 Score、Member 排序
    std::set<ZSetEntry, ZSetEntryCompare> ordered_;
};
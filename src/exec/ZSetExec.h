#include "ExecBase.h"
#include "DataBaseManager.h"
#include <charconv>
#include <cmath>

class ZSetExec{
public:
    //ZADD key score1 member1 [score2 member2 ...]
    //加入或更新成员
    execResult ZADD(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<4||(argv.size()-2)%2!=0){
            return execResult{execStatus::invalidArgs};
        }

        const std::string& key=argv[1];
        size_t n=(argv.size()-2)/2;

        std::vector<std::pair<std::string,double>> vet;
        for(size_t i=0;i<n;i++){
            const std::string& score=argv[2+i*2];
            const std::string& member=argv[2+i*2+1];
            
            double _score=0;
            if(!doubleParse(score,_score)){
                return execResult{execStatus::invalidArgs};
            }
            vet.emplace_back(member,_score);
        }

        RedisObject tmp;
        if(!db->get(key,&tmp)){
            ZSetValue zv;
            size_t cnt=0;

            for(const auto& [member,score]:vet){
                if(zv.AddOrUpdate(member,score)==ZAddResult::ADDED){
                    ++cnt;
                }
            }

            db->insert(key,RedisObject(zv));
            execResult r;
            r.status_=execStatus::ok;
            r.cnt_=cnt;
            r.mutated_=(cnt>0);
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};   
        }

        size_t cnt=0;
        for(const auto& [member,score]:vet){
            if(zset->AddOrUpdate(member,score)==ZAddResult::ADDED){
                ++cnt;
            }
        }

        if(cnt){
            db->update(key,std::move(tmp));
        }
        execResult r;
        r.status_=execStatus::ok;
        r.cnt_=cnt;
        r.mutated_=(cnt>0);
        return r;
    }
    
    //ZSCORE key member
    //查某个成员的score
    execResult ZSCORE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.score_=std::nullopt;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};
        }

        execResult r;
        r.score_=zset->Score(argv[2]);
        r.status_=execStatus::ok;
        return r;
    }

    //ZRANK key member
    //正序排名从0开始
    execResult ZRANK(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.rank_=std::nullopt;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};    
        }

        execResult r;
        r.rank_=zset->Rank(argv[2]);
        r.status_=execStatus::ok;
        return r;
    }

    //ZREVRANK key member
    //倒序排名
    execResult ZREVRANK(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.rank_=std::nullopt;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};    
        }

        execResult r;
        r.rank_=zset->Rank(argv[2],true);
        r.status_=execStatus::ok;
        return r;
    }

    //ZCARD key
    //成员总数
    execResult ZCARD(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.cnt_=0;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};    
        }

        execResult r;
        r.cnt_=zset->Size();
        r.status_=execStatus::ok;
        return r;
    }

    //ZCOUNT key min max
    //统计score在区间内的成员数
    execResult ZCOUNT(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        double min=0.0;
        double max=0.0;

        if(!doubleParse(argv[2],min)||!doubleParse(argv[3],max)){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.cnt_=0;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};
        }

        std::vector<ZSetEntry> entries=zset->RangeByScore(min,max);
        execResult r;
        r.cnt_=entries.size();
        r.status_=execStatus::ok;
        return r;
    }

    //ZREM key member1 [member2 ...]
    //删除成员
    execResult ZREM(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.cnt_=0;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};
        }

        size_t cnt=0;
        for(size_t i=2;i<argv.size();i++){
            if(zset->Remove(argv[i])){
                ++cnt;
            }
        }

        if(cnt){
            if(zset->Empty()){
                db->remove(argv[1]);
            }else{
                db->update(argv[1],std::move(tmp));
            }
        }


        execResult r{execStatus::ok};
        r.cnt_=cnt;
        r.mutated_=(cnt>0);
        return r;
    }

    //ZRANGE key start stop
    //按排名取一段，支持负下标
    execResult ZRANGE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        int64_t start=0;
        int64_t stop=0;
        
        if(!int64_tParse(argv[2],start)||!int64_tParse(argv[3],stop)){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};    
        }

        execResult r;
        r.values_=zset->RangeByRank(start,stop);
        r.status_=execStatus::ok;
        return r;
    }

    //ZREVRANGE key start stop
    //倒序取一段
    execResult ZREVRANGE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        int64_t start=0;
        int64_t stop=0;
        
        if(!int64_tParse(argv[2],start)||!int64_tParse(argv[3],stop)){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};    
        }

        execResult r;
        r.values_=zset->RangeByRank(start,stop,true);
        r.status_=execStatus::ok;
        return r;
    }

    //ZRANGEBYSCORE key min max
    //按score区间查
    execResult ZRANGEBYSCORE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        double min=0.0;
        double max=0.0;
        
        if(!doubleParse(argv[2],min)||!doubleParse(argv[3],max)){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};   
        }

        execResult r;
        r.values_=zset->RangeByScore(min,max);
        r.status_=execStatus::ok;
        return r;
    }

    //ZREVRANGEBYSCORE key min max
    //倒序按score区间查
    execResult ZREVRANGEBYSCORE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        double min=0.0;
        double max=0.0;
        
        if(!doubleParse(argv[2],min)||!doubleParse(argv[3],max)){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};   
        }

        execResult r;
        r.values_=zset->RangeByScore(min,max,true);
        r.status_=execStatus::ok;
        return r;
    }

    //ZRANGEBYLEX key min max
    //score相同时按member字典序查
    execResult ZRANGEBYLEX(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ZSetValue* zset=tmp.asIf<ZSetValue>()){
            uint64_t minScore=0;
            uint64_t maxScore=0;

            auto int64_tParse=[](const std::string& in,int64_t& out){
                auto begin=in.data();
                auto end=in.data()+in.size();
                auto [ptr,err]=std::from_chars(begin,end,out,10);
                return ptr==end&&err==std::errc{};
            };

            if(!int64_tParse(argv[2],start)||!int64_tParse(argv[3],stop)){
                return execResult{execStatus::invalidArgs};
            }
            
            execResult r;
            r.values_=zset->RangeByScore()
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //ZREMRANGEBYRANK key start stop
    //按排名区间删
    execResult ZREMRANGEBYRANK(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r;
            r.status_=execStatus::ok;
            r.cnt_=0;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};
        }

        int64_t start=0;
        int64_t stop=0;

        if(!int64_tParse(argv[2],start)||!int64_tParse(argv[3],stop)){
            return execResult{execStatus::invalidArgs};
        }
        
        std::vector<ZSetEntry> entries=zset->RangeByRank(start,stop);
        
        size_t cnt=0;
        for(const auto& entry:entries){
            if(zset->Remove(entry.member)){
                ++cnt;
            }
        }

        if(cnt>0){
            if(zset->Empty()){
                db->remove(argv[1]);
            }else{
                db->update(argv[1],std::move(tmp));
            }
        }

        execResult r;
        r.mutated_=(cnt>0);
        r.cnt_=cnt;
        r.status_=execStatus::ok;
        return r;
    }

    //ZREMRANGEBYSCORE key min max
    //按score区间删
    execResult ZREMRANGEBYSCORE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            execResult r;
            r.status_=execStatus::ok;
            r.cnt_=0;
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(!zset){
            return execResult{execStatus::wrongType};
        }

        double min=0.0;
        double max=0.0;

        if(!doubleParse(argv[2],min)||!doubleParse(argv[3],max)){
            return execResult{execStatus::invalidArgs};
        }
        
        std::vector<ZSetEntry> entries=zset->RangeByScore(min,max);
        
        size_t cnt=0;
        for(const auto& entry:entries){
            if(zset->Remove(entry.member)){
                ++cnt;
            }
        }

        if(cnt>0){
            if(zset->Empty()){
                db->remove(argv[1]);
            }else{
                db->update(argv[1],std::move(tmp));
            }
        }

        execResult r;
        r.mutated_=(cnt>0);
        r.cnt_=cnt;
        r.status_=execStatus::ok;
        return r;
    }

    //ZPOPMIN key [count]
    //弹出score最小的
    execResult ZPOPMIN(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2&&argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        int64_t count=0;
        if(argv.size()==3){
            if(!int64_tParse(argv[2],count)||count<0){
                return execResult{execStatus::invalidArgs};
            }
        }else{
            count=1;
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            //count为0或者没有这个key返回空数组
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(zset==nullptr){
            return execResult{execStatus::wrongType};
        }

        if(count==0){
            //count为0或者没有这个key返回空数组
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        execResult r;
        auto& entries=r.values_.emplace<std::vector<ZSetEntry>>();
        
        while(count--){
            auto entry=zset->PopMin();
            if(!entry.has_value()){
                break;
            }
            entries.emplace_back(*entry);
        }

        if(zset->Empty()){
            db->remove(argv[1]);
        }else{
            if(!entries.empty()){
                db->update(argv[1],std::move(tmp));
            }
        }

        if(!entries.empty()){
            r.mutated_=true;
        }
        r.status_=execStatus::ok;
        return r;
    }

    //ZPOPMAX key [count]
    //弹出score最大的
    execResult ZPOPMAX(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2&&argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        int64_t count=0;
        if(argv.size()==3){
            if(!int64_tParse(argv[2],count)||count<0){
                return execResult{execStatus::invalidArgs};
            }
        }else{
            count=1;
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            //count为0或者没有这个key返回空数组
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        ZSetValue* zset=tmp.asIf<ZSetValue>();
        if(zset==nullptr){
            return execResult{execStatus::wrongType};
        }

        if(count==0){
            //count为0或者没有这个key返回空数组
            execResult r{execStatus::ok};
            r.values_=std::vector<ZSetEntry>{};
            return r;
        }

        execResult r;
        auto& entries=r.values_.emplace<std::vector<ZSetEntry>>();
        
        while(count--){
            auto entry=zset->PopMax();
            if(!entry.has_value()){
                break;
            }
            entries.emplace_back(*entry);
        }

        if(zset->Empty()){
            db->remove(argv[1]);
        }else{
            if(!entries.empty()){
                db->update(argv[1],std::move(tmp));
            }
        }

        if(!entries.empty()){
            r.mutated_=true;
        }
        r.status_=execStatus::ok;
        return r;
    }

    //ZINTER numkeys k1 k2 ...
    //求交集

    //ZUNION numkeys k1 k2 ...
    //求并集

    //ZDIFF numkeys k1 k2 ...
    //求差集
private:
    bool int64_tParse(const std::string& in,int64_t& out){
        if(in.empty()){
            return false;
        }
        const char* begin=in.data();
        const char* end=in.data()+in.size();
        auto [ptr,err]=std::from_chars(begin,end,out,10);
        return ptr==end&&err==std::errc{};
    };

    bool size_tParse(const std::string& in,size_t& out){
        if(in.empty()){
            return false;
        }
        const char* begin=in.data();
        const char* end=in.data()+in.size();
        auto [ptr,err]=std::from_chars(begin,end,out,10);
        return ptr==end&&err==std::errc{};
    };

    bool doubleParse(const std::string& in,double& out){
        if(in.empty()){
            return false;
        }
        errno=0;
        char* end=nullptr;
        double val=std::strtod(in.c_str(),&end);
        if(end!=in.c_str()+in.size()||errno==ERANGE||!std::isfinite(val)){
            return false;
        }
        out=val;
        return true;
    };
};
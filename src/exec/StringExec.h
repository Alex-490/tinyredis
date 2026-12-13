#include "ExecBase.h"
#include "DataBaseManager.h"

class StringExec{
public:
    //SET key value
    //设置字符串覆盖旧值
    execResult SET(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        const std::string& key=argv[1];
        const std::string& value=argv[2];

        db->set(key,RedisObject(StringValue(value)));

        execResult r;
        r.status_=execStatus::ok;
        r.mutated_=true;
        return r;
    }

    //GET key
    //取字符串
    execResult GET(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            execResult r;
            r.status_=execStatus::ok;
            r.strVal_={string->Get()};
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //DEL key [key ...]
    //删除一个或多个key
    execResult DEL(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<2){
            return execResult{execStatus::invalidArgs};
        }

        size_t cnt=0;
        for(size_t i=1;i<argv.size();i++){
            const std::string& key=argv[i];
            
            if(db->remove(key)){
                ++cnt;
            }
        }

        execResult r;
        r.cnt_=cnt;
        r.mutated_=(cnt>0);
        return r;
    }

    //STRLEN key
    //取字符串长度
    execResult STRLEN(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        const std::string& key=argv[1];

        RedisObject tmp;
        if(!db->get(key,&tmp)){
            execResult r;
            r.status_=execStatus::ok;
            r.len_=0;
            return r;
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            execResult r;
            r.status_=execStatus::ok;
            r.len_=string->Size();
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //APPEND key value
    //追加到末尾返回新长度
    execResult APPEND(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        const std::string& key=argv[1];
        const std::string& value=argv[2];

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            StringValue sv;
            execResult r;
            r.len_=sv.Append(value);
            db->insert(key,RedisObject(sv));

            r.status_=execStatus::ok;
            r.mutated_=true;
            return r;
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            execResult r;
            r.len_=string->Append(value);
            db->update(key,std::move(tmp));
            r.status_=execStatus::ok;
            r.mutated_=true;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //INCR key
    //整数＋1
    execResult INCR(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //DECR key
    //整数-1
    execResult INCR(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //INCRBY key n
    //整数＋n
    execResult INCRBY(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //DECRBY key n
    //整数-n
    execResult DECRBY(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //INCRBYFLOAT key f
    //浮点数＋f
    execResult INCRBYFLOAT(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(StringValue* string=tmp.asIf<StringValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //MSET k1 v1 k2 v2...
    //批量设置
    execResult MSET(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<3||(argv.size()-1)%2!=0){
            return execResult{execStatus::invalidArgs};
        }

        size_t n=(argv.size()-1)/2;

        for(size_t i=0;i<n;i++){
            const std::string& key=argv[1+i*2];
            const std::string& value=argv[1+i*2+1];

            db->set(key,RedisObject(StringValue(value)));
        }

        execResult r{execStatus::ok};
        r.mutated_=true;
        return r;
    }

    //MGET k1 k2...
    //批量读取
    execResult MGET(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<2){
            return execResult{execStatus::invalidArgs};
        }

        size_t n=argv.size()-1;

        execResult r;
        r.status_=execStatus::ok;
        r.strVal_.reserve(n);

        for(size_t i=0;i<n;i++){
            RedisObject tmp;
            if(!db->get(argv[1+i],&tmp)){
                //return execResult{execStatus::notFoundKey};
                r.strVal_.emplace_back(std::nullopt);
                continue;
            }

            if(StringValue* string=tmp.asIf<StringValue>()){
                r.strVal_.emplace_back(string->Get());
            }else{
                r.strVal_.emplace_back(std::nullopt);
            }
        }

        return r;
    }

    //SETNX key value
    //key不存在才设置
    execResult SETNX(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        const std::string& key=argv[1];
        const std::string& value=argv[2];

        bool inserted=db->insert(key,RedisObject(StringValue(value)));
        execResult r;
        r.status_=execStatus::ok;
        r.mutated_=inserted;
        return r;
    }

    //SETEX key seconds value
    //设置并带过期时间
    execResult SETNX(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        const std::string& key=argv[1];
        const std::string& value=argv[3];
        
        size_t seconds=0;
        auto [ptr,err]=std::from_chars(argv[2].data(),argv[2].data()+argv[2].size(),seconds,10);
        if(err!=std::errc{}||ptr!=argv[2].data()+argv[2].size()){
            
        }

        bool seted=db->set(key,RedisObject(StringValue(value)));
        execResult r;
        r.status_=execStatus::ok;
        r.mutated_=seted;
        return r;
    }
private:
    // StringValue* getObj(const std::vector<std::string>& argv,RedisDB* db){
    //     RedisObject tmp;
    //     if(!db->get(argv[1],&tmp)){
    //         return nullptr;
    //     }

    //     if(StringValue* string=tmp.asIf<StringValue>()){

    //     }
    // }
};
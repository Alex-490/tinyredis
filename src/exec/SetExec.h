#include "ExecBase.h"
#include "DataBaseManager.h"
#include "SetValue.h"

class SetExec{
public:
    //SADD key m1 m2...
    //加入成员已存在就跳过
    execResult SADD(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<3){
            return execResult{execStatus::invalidArgs};
        }

        const std::string& key=argv[1];

        RedisObject tmp;
        if(!db->get(key,&tmp)){
            SetValue sv;
            size_t cnt=0;
            for(size_t i=2;i<argv.size();i++){
                if(sv.Add(argv[i])){
                    ++cnt;
                }
            }
            db->insert(key,RedisObject(sv));

            execResult r;
            r.cnt_=cnt;
            r.status_=execStatus::ok;
            r.mutated_=(cnt>0);
            return r;
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            size_t cnt=0;
            for(size_t i=2;i<argv.size();i++){
                if(set->Add(argv[i])){
                    ++cnt;
                }
            }
            if(cnt){
                db->update(key,tmp);
            }

            execResult r;
            r.cnt_=cnt;
            r.status_=execStatus::ok;
            r.mutated_=(cnt>0);
            return r;
        }        

        return execResult{execStatus::wrongType};
    }

    //SREM key m1 m2...
    //删除指定成员
    execResult SREM(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            std::vector<std::string> vet(argv.begin()+1,argv.end());

            execResult r;
            r.cnt_=set->RemoveMembers(vet);
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SMEMBERS key
    //返回全部成员
    execResult SMEMBERS(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            auto members=set->Members();
            for(auto& m:members){
                r.strVal_.emplace_back(m);
            }
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SISMEMBER key member
    //判断成员在不在，返回1/0
    execResult SISMEMBER(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            r.exist_=set->Contains(argv[2]);
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SCARD key
    //返回集合元素数量
    execResult SCARD(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            r.cnt_=set->Size();
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SPOP key [count]
    //随机弹出并删除成员
    execResult SPOP(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SRANDMEMBER key [count]
    //随机取出成员但不删除
    execResult SRANDMEMBER(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SINTER k1 k2...
    //交集
    execResult SINTER(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SUNION k1 k2...
    //并集
    execResult SUNION(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SDIFF k1 k2...
    //差集
    execResult SDIFF(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SINTERSTORE dest k1 k2...
    //交集结果写入dest
    execResult SINTERSTORE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SUNIONSTORE dest k1 k2...
    //并集结果写入dest
    execResult SUNIONSTORE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SDIFFSTORE dest k1 k2...
    //差集结果写入dest
    execResult SDIFFSTORE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //SMOVE source dest member
    //把成员从一个集合挪到另一个集合
    execResult SMOVE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(SetValue* set=tmp.asIf<SetValue>()){
            execResult r;
            
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }
private:
};
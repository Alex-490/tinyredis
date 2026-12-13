#include "ExecBase.h"
#include "DataBaseManager.h"

class HashExec{
    //HSET key f1 v1[f2 v2...]
    //一个或多个
    execResult HSET(const std::vector<std::string>& argv,RedisDB* db){
        if((argv.size()-2)%2!=0){
            return execResult{execStatus::invalidArgs};
        }
            
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){

        }else{

        }
        
    }

    //HGET key field
    //取field的值
    execResult HGET(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            if(auto val=hash->GetField(argv[2])){
                return execResult{execStatus::ok,{val}};
            }else{
                return execResult{execStatus::notFoundValue,{}};
            }
        }

        return execResult{execStatus::wrongType};
    }

    //HMGET key f1,f2...
    //取多个field的值
    execResult HMGET(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<=3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        std::vector<std::optional<std::string>> vet;
        if(HashValue* hash=tmp.asIf<HashValue>()){
            for(size_t i=2;i<argv.size();i++){
                if(auto val=hash->GetField(argv[i])){
                    vet.emplace_back(val);
                }else{
                    vet.emplace_back(std::nullopt);
                }
            }
            return execResult{execStatus::ok,vet};
        }

        return execResult{execStatus::wrongType};
    }

    //HDEL key f1 f2
    //删完后这个hashvalue会消失
    execResult HDEL(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            std::vector<std::string> vet(argv.begin()+2,argv.end());
            hash->DeleteFields(vet);
            if(hash->Empty()){
                db->remove(argv[1]);
            }            

            return execResult{execStatus::ok};
        }

        return execResult{execStatus::wrongType};
    }

    //HEXISTS key field
    execResult HEXISTS(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            execResult r;
            if(hash->ContainsField(argv[2])){
                r=execResult::exist(execStatus::ok,true);
            }else{
                r=execResult::exist(execStatus::ok,false);
            }
            return r; 
        }

        return execResult{execStatus::wrongType};
    }

    //HLEN key
    //获取hash里面field的总数量
    execResult HLEN(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            execResult r;
            r.cnt_=hash->Size();
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //HKEYS key
    //取出所有fields
    execResult HKEYS(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            execResult r;
            r.status_=execStatus::ok;
            r.values_=hash->getAllFields();
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //HVALS key
    //取出所有fields对应的值
    execResult HKEYS(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            execResult r;
            r.status_=execStatus::ok;
            r.values_=hash->getAllValues();
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //HGETALL key
    //取出所有fields和对应的值
    execResult HKEYS(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            execResult r;
            r.status_=execStatus::ok;
            r.values_=hash->GetAll();
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //HINCRBY key field num
    //字段整数增减
    execResult HINCRBY(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //HINCRBYFLOAT key field num
    //字段浮点数增减
    execResult HINCRBYFLOAT(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //HSETNX key field val
    //字段不存在才设置
    execResult HSETNX(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }

        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(HashValue* hash=tmp.asIf<HashValue>()){
            if(!hash->ContainsField(argv[2])){
                if(!hash->SetField(argv[2],argv[3])){
                    return execResult{execStatus::error};
                }
                return execResult{execStatus::ok,true};
            }
        }

        return execResult{execStatus::wrongType};
    }

    //HSTRLEN key field
    //查看field对应字符串长度

    //HSCAN key cursor MATCH ... COUNT ...
    //遍历迭代，非阻塞，替代HGETALL

    //HRANDFIELD
    //随机拿hash里的字段
};
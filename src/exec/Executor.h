#include "HashExec.h"

//负责命令执行的类
class Executor{
public:
    execResult exec(const std::vector<std::string>& argv){
        if(argv.empty())    return execResult{execStatus::notFoundKey};
        
        RedisDB* db=dbm_->getCurrDB();

        if(argv[0]=="HSET"){
            return HashExec::HSET(argv,db);
        }else if(argv[0]=="HGET"){
            return 
        }else if(argv[0]=="HMGET"){

        }else if(argv[0]=="HDEL"){

        }else if(argv[0]=="HEXISTS"){

        }else if(argv[0]=="HLEN"){

        }else if(argv[0]=="HKEYS"){

        }else if(argv[0]=="HVALS"){

        }else if(argv[0]=="HGETALL"){

        }else if(argv[0]=="HINCRBY"){

        }else if(argv[0]=="HINCRBYFLOAT"){

        }else if(argv[0]=="HSETNX"){

        }else if(argv[0]=="HSTRLEN"){

        }else if(argv[0]=="HSCAN"){

        }else if(argv[0]=="HRANDFIELD"){

        }

        return {};
    }


private:
    DataBaseManager* dbm_;
};
#include "ExecBase.h"
#include "DataBaseManager.h"
#include <charconv>

class ListExec{
    //LPUSH key v1 v2...
    //从列表左端插入
    execResult LPUSH(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            for(size_t i=2;i<argv.size();i++){
                list->PushFront(argv[i]);
            }
        }

        return execResult{execStatus::wrongType};
    }

    //RPUSH key v1 v2...
    //从列表右端插入
    execResult RPUSH(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()<3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            for(size_t i=2;i<argv.size();i++){
                list->PushBack(argv[i]);
            }
        }

        return execResult{execStatus::wrongType};
    }

    //LPOP key
    //弹出左端第一个元素
    execResult LPOP(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            auto s=list->PopFront();
            
            execResult r;
            r.mutated_=true;
            r.status_=execStatus::ok;
            r.strVal_={s};
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //RPOP key
    //弹出右端第一个元素
    execResult RPOP(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            auto s=list->PopBack();
            
            execResult r;
            r.mutated_=true;
            r.status_=execStatus::ok;
            r.strVal_={s};
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //LRANGE key start stop
    //取区间元素，支持负下标，-1是最后一个
    execResult LRANGE(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            auto s=list->PopFront();
            
            execResult r;
            r.mutated_=true;
            r.status_=execStatus::ok;
            r.strVal_={s};
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //LLEN key
    //列表长度
    execResult LLEN(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=2){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            execResult r;
            r.cnt_=list->Size();
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //LINDEX key index
    //按下标取单个元素
    execResult LINDEX(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            size_t idx=0;
            auto [ptr,ec]=std::from_chars(argv[2].data(),argv[2].data()+argv[2].size(),idx,10);
            if(ec!=std::errc{}|ptr!=argv[2].data()+argv[2].size()){
                return execResult{execStatus::error};
            }

            execResult r;
            r.strVal_={list->Index(idx)};
            r.status_=execStatus::ok;
            return r;
        }

        return execResult{execStatus::wrongType};
    }

    //LSET key index value
    //修改指定下标位置的值
    execResult LSET(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            size_t idx=0;
            auto [ptr,ec]=std::from_chars(argv[2].data(),argv[2].data()+argv[2].size(),idx,10);
            if(ec!=std::errc{}|ptr!=argv[2].data()+argv[2].size()){
                return execResult{execStatus::error};
            }

            if(!list->SetAt(idx,argv[3])){
                return execResult{execStatus::error};
            }
            
            return execResult{execStatus::ok};
        }

        return execResult{execStatus::wrongType};
    }

    //LREM key count value
    //删除匹配value的元素
    //count >0 从头删count个 count<0 从尾删|count|个 count==0 全删
    execResult LREM(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            size_t count=0;
            auto [ptr,ec]=std::from_chars(argv[2].data(),argv[2].data()+argv[2].size(),count,10);
            if(ec!=std::errc{}|ptr!=argv[2].data()+argv[2].size()){
                return execResult{execStatus::error};
            }

            
            
            return execResult{execStatus::ok};
        }

        return execResult{execStatus::wrongType};
    }

    //LINSERT key BEFORE/AFTER pivot value
    //在某个元素前后插入
    execResult LINSERT(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=5){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            size_t idx=0;
            auto [ptr,ec]=std::from_chars(argv[2].data(),argv[2].data()+argv[2].size(),idx,10);
            if(ec!=std::errc{}|ptr!=argv[2].data()+argv[2].size()){
                return execResult{execStatus::error};
            }

            if(!list->SetAt(idx,argv[3])){
                return execResult{execStatus::error};
            }
            
            return execResult{execStatus::ok};
        }

        return execResult{execStatus::wrongType};
    }

    //LTRIM key start stop
    //只保留区间其余砍掉
    execResult LTRIM(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=4){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //RPOPLPUSH source destination
    //从source右端弹出塞进destination左端
    execResult RPOPLPUSH(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }

    //BLPOP/BRPOP key timeout
    //阻塞版弹出，空列表等待
    execResult RPOPLPUSH(const std::vector<std::string>& argv,RedisDB* db){
        if(argv.size()!=3){
            return execResult{execStatus::invalidArgs};
        }
        RedisObject tmp;
        if(!db->get(argv[1],&tmp)){
            return execResult{execStatus::notFoundKey};
        }

        if(ListValue* list=tmp.asIf<ListValue>()){
            
        }

        return execResult{execStatus::wrongType};
    }
};
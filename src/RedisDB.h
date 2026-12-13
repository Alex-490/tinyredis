#include <unordered_map>
#include <mutex>
#include "RedisObject.h"
#include <chrono>
#include <unistd.h>

class LockGuard{
public:
    LockGuard(){

    }

    ~LockGuard(){

    }
private:
    
};

// RedisDB 不应该知道自己是通过 RDB 恢复的，还是通过 AOF 恢复的，也不应该知道自己是否正在向从节点复制数据。
// 它只负责管理数据库状态。持久化和复制应该作为外围模块，观察或接收数据库的变更。
// 这样将来你更换持久化方式，不需要修改数据库本身。

//一个Redis数据库
class RedisDB{
public:
    //必须加入
    bool set(const std::string& key,const RedisObject& value){
        
    }

    //插入，有就不行
    bool insert(const std::string& key,const RedisObject& value){
        std::lock_guard<std::mutex> lock(mutex_);
        
        //已存在就报错
        auto it=data_.find(key);
        if(it!=data_.end()){
            return false;
        }

        //需要再确定expire_里面有这个key么？
        data_.emplace(key,value);
        if(value.hasExpire()){
            expire_.emplace(key,value.expireValue());
        }
        return true;
    }

    bool remove(const std::string& key){
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it=data_.find(key);
        if(it==data_.end()){
            return false;
        }

        if(it->second.hasExpire()){
            if(expire_.find(key)!=expire_.end()){//保险起见
                expire_.erase(key);
            }
        }

        data_.erase(it);
        return true;
    }

    //更新，没有就不行
    bool update(const std::string& key,const RedisObject& value){
        std::lock_guard<std::mutex> lock(mutex_);
        
        //如果没有，return false
        auto it=data_.find(key);
        if(it==data_.end()){
            return false;
        }
        
        it->second=value;

        //如果原本是限时数据
        if(it->second.hasExpire()){
            if(value.hasExpire()){

            }
        }else{//原本不是限时数据

        }
    }

    bool get(const std::string& key,RedisObject* value){
        std::lock_guard<std::mutex> lock(mutex_);

        auto it=data_.find(key);
        if(it==data_.end()){
            return false;
        }

        *value=it->second;
        return true;
    }

    //均衡清理超时数据
    void batchRemoveExpired(){
        size_t cnt=0;
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it=expire_.begin();
        while(cnt!=times_&&it!=expire_.end()){
            if(it->second <= std::chrono::system_clock::now()){
                data_.erase(it->first);
                expire_.erase(it);
                cnt++;
            }else{
                ++it;
            }
        }
    }

    //AOF rewrite
    bool allKVtoResp(){
        if(fork()==0){
            std::lock_guard<std::mutex> lock(mutex_);
            for(const auto& [key,value]:data_){
                auto it=expire_.find(key);
                if(it!=expire_.end()&&it->second<std::chrono::steady_clock::now()){
                    
                }
            }
        }
        
    }



    std::unordered_map<std::string,RedisObject>* getDataBase(){
        return &data_;
    }


private:
    std::unordered_map<std::string,RedisObject> data_;
    std::unordered_map<std::string,time_t>  expire_;//限时数据
    //expire_能用优先队列么？方便删除，防止有的数据一直存在
    std::mutex mutex_;
    size_t times_;//清理超时数据的次数，防止一次清理过多

    friend class LockGuard;
};



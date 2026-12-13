#include "RedisDB.h"
#include <vector>
#include <memory>

//
class DataBaseManager{
public:
    size_t size(){
        return dataBases_.size();
    }    

    RedisDB* getDB(size_t index){
        if(index>=dataBases_.size()){
            return nullptr;
        }

        return dataBases_[index].get();
    }

    void setCurrDB(size_t id){
        currId_=id;
    }

    RedisDB* getCurrDB()const{
        return dataBases_[currId_].get();
    }
private:
    std::vector<std::unique_ptr<RedisDB>> dataBases_;
    size_t currId_;//当前使用的数据库Id
};
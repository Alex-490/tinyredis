#include "DataBaseManager.h"
#include <fstream>

class RDBLoader{
    template <typename T>
    bool readPod(std::ifstream& in,T& val){
        in.read(reinterpret_cast<char*>(&val),sizeof(T));
        return in.good();
    }

    //反序列化数据库
    bool recover(const std::string& path){
        std::ifstream in(path,std::ios::binary);
        if(!in.is_open()){
            return false;
        }

        size_t count=0;
        if(!in.read(reinterpret_cast<char*>(&count),sizeof(size_t))){
            return false;
        }

        std::unordered_map<std::string,RedisObject> tmp;
        std::unordered_map<std::string,time_t> expireTmp;
        tmp.reserve(count);
        expireTmp.reserve(count);

        for(size_t i=0;i<count;i++){
            size_t keySize=0,valueSize=0;
            if(!in.read(reinterpret_cast<char*>(&keySize),sizeof(size_t))){
                return false;
            }
            std::string key(keySize,'\0');
            if(!in.read(reinterpret_cast<char*>(&key),keySize)){
                return false;
            }
            if(!in.read(reinterpret_cast<char*>(&valueSize),sizeof(size_t))){
                return false;
            }
            std::string value(valueSize,'\0');
            if(!in.read(reinterpret_cast<char*>(&value),valueSize)){
                return false;
            }
            uint8_t type=0;
            if(!in.read(reinterpret_cast<char*>(&type),sizeof(uint8_t))){
                return false;
            }
            uint8_t hasExpire=0;
            if(!in.read(reinterpret_cast<char*>(&hasExpire),sizeof(uint8_t))){
                return false;
            }
            time_t after=0;
            if(hasExpire){
                if(!in.read(reinterpret_cast<char*>(&after),sizeof(time_t))){
                    return false;
                }
            }

            //如何根据type把value还原成对应的redisObj呢？
            tmp.emplace(key,value);
            
            
            if(hasExpire&&after>std::chrono::steady_clock::now()){
                expireTmp.emplace(key,after);
            }
        }
    }

private:

};
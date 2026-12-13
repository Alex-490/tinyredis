#include "DataBaseManager.h"
#include <fstream>

class RDBSerializer{
public:
    template <typename T>
    bool writePod(std::ofstream& out,T& val){
        out.write(reinterpret_cast<const char*>(&val),sizeof(T));
        return out.good();
    }

    //序列化数据库
    bool save(const std::string& path,RedisDB* db){
        std::ofstream out(path,std::ios::binary|std::ios::trunc);
        if(!out.is_open()){
            return false;
        }

        // count|data|data|data|....
        auto map=db->getDataBase();
        size_t count=map->size();

        if(!out.write(reinterpret_cast<const char*>(&count),sizeof(size_t))){
            return false;
        }

        for(const auto& [key,value]:*map){
            uint8_t hasExpire=static_cast<uint8_t>(value.hasExpire()?1:0);
            time_t after=0;
            if(hasExpire){
                after=value.expireValue();
                if(after<std::chrono::steady_clock::now()){
                    continue;//超时了就不存这条kv
                }
            }

            // data = |keysize|key|valuesize|value|type|hasExpire|expire
            size_t keySize=sizeof(key);
            if(!out.write(reinterpret_cast<const char*>(&keySize),keySize)){
                return false;
            }
            if(!out.write(reinterpret_cast<const char*>(&key),keySize)){
                return false;
            }
            size_t valueSize=sizeof(value);
            if(!out.write(reinterpret_cast<const char*>(&valueSize),valueSize)){
                return false;
            }
            if(!out.write(reinterpret_cast<const char*>(&value),valueSize)){
                return false;
            }
            uint8_t type=static_cast<uint8_t>(value.type());
            if(!out.write(reinterpret_cast<const char*>(&type),sizeof(uint8_t))){
                return false;
            }
            
            if(!out.write(reinterpret_cast<const char*>(&hasExpire),sizeof(uint8_t))){
                return false;
            }
            if(hasExpire){
                after=value.expireValue();
                if(!out.write(reinterpret_cast<const char*>(&after),sizeof(time_t))){
                    return false;
                }   
            }
        }

        return true;
    }

private:

};
#include "RedisObject.h"
#include <fstream>
#include "DataBaseManager.h"
#include <unistd.h>

//一条AOF记录
class AOFRecord{
public:


private:
    size_t id_;//属于哪个数据库
};

//AOF日志管理类
class AOFManager{
public:
    AOFManager(const std::string& fileName):fileName_(fileName){
        std::ofstream out(fileName,std::ios::binary|std::ios::trunc);
        if(!out.is_open()){
            throw std::runtime_error("open AOFfile failed\n");
        }
        
        out_=std::move(out);
    }

    //追加一条操作到AOF日志
    bool append(const std::string& command){
        //std::ofstream out(fileName,std::ios::binary|std::ios::trunc);//太浪费资源了
        if(rewriting_){
            return appendTmp(command);
        }

        if(!out_.is_open()){
            return false;
        }

        // command's size|command
        size_t size=command.size();
        if(!out_.write(reinterpret_cast<const char*>(&size),sizeof(size_t))){
            return false;
        }
        if(!out_.write(reinterpret_cast<const char*>(&command),size)){
            return false;
        }

        return true;
    }

    //追加入临时文件
    bool appendTmp(const std::string& command){
        if(!outTmp_.is_open()){
            return false;
        }

        // command's size|command
        size_t size=command.size();
        if(!outTmp_.write(reinterpret_cast<const char*>(&size),sizeof(size_t))){
            return false;
        }
        if(!outTmp_.write(reinterpret_cast<const char*>(&command),size)){
            return false;
        }

        return true;
    }

    //根据数据库现状重写aof日志
    bool reWrite(const std::string& fileName){
        rewriting_=true;
        out_.close();

        std::ofstream out(fileName,std::ios::binary);
        if(!out.is_open()){
            throw std::runtime_error("open temp AOFfile failed\n");
        }

        size_t size=dbm_->size();
        for(size_t i=0;i<size;i++){
            RedisDB* dataBase=dbm_->getDB(i);
            
            //子进程
            if(fork()==0){
                
            }else{

            }
        }

        
    }

private:
    std::ofstream out_;//活跃的文件本体，常态开启
    std::string fileName_;//日志文件
    std::ofstream outTmp_;//临时文件
    bool rewriting_;
    DataBaseManager* dbm_;
};



//只追加写日志
class AOFWriter{
public:


    //每秒同步一次日志到磁盘
    bool fsyncPerSecond(){

    }

    //每次命令同步一次日志到磁盘
    bool fsyncPerAppend(){

    }

    //同步功能交给操作系统
    bool fsyncByOs(){

    }
private:
    
};
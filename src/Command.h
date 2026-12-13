#include <string>
#include <vector>

//一条命令
class Command{
public:
    Command(const std::string& s):str_(s){
        parse();
    }

    //把命令保存到command_里面
    void parse(){
        command_.clear();
        str_.append(" ");

        size_t i=0;
        size_t len=0;
        size_t pos=i;
        while(i<command_.size()){
            if(str_[i]==' '){
                command_.emplace_back(str_.substr(pos,len));
                len=0;
                pos=i+1;
                ++i;
            }else{
                ++len;
                ++i;
            }
        }
    }

    
private:
    std::string str_;
    std::vector<std::string> command_;
};
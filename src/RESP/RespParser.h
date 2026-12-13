#include "RespValue.h"
#include <string_view>
#include <string>

enum class RespParseStatus {
    ok,
    NeedMoreData,
    error
};

//Resp字节流解析
class RespParser{
public:
    RespParseStatus tryParse(std::string_view input,std::vector<std::string>& RespVet){
        if(input.empty()){
            return RespParseStatus::NeedMoreData;
        }

        //解析参数个数行：*<argc>\r\n
        if(input[0]!='*'){
            return RespParseStatus::error;
        }

        std::pair<RespParseStatus,size_t> ret=findNextRN(input,1);
        if(ret.first!=RespParseStatus::ok){
            return ret.first;
        }
        size_t pos=ret.second+2;

        // *  xxx23      4              /r             /n
        //               ret.second-1   ret.second
        ret=getANum(input,1,ret.second-1);
        if(ret.first!=RespParseStatus::ok){
            return ret.first;
        }
        size_t argc=ret.second;

        //逐个解析 <argc> 个 Bulk String：$ <len>\r\n<bytes>\r\n
        for(size_t i=0;i<argc;i++){
            if(pos>=input.size()){
                return RespParseStatus::NeedMoreData;
            }
            //pos现在的位置是 $
            if(input[pos]!='$'){
                return RespParseStatus::error;
            }
            ++pos;//现在pos是表示len的字段的开始下标

            ret=findNextRN(input,pos);
            if(ret.first!=RespParseStatus::ok){
                return ret.first;
            }
            size_t rPos=ret.second;// 第一个 \r 在input的下标

            ret=getANum(input,pos,ret.second-1);
            if(ret.first!=RespParseStatus::ok){
                return ret.first;
            }

            size_t bytes=ret.second;
            pos=rPos+2;//从pos开始bytes个就是要保存的

            if(pos+bytes-1>=input.size()){
                return RespParseStatus::NeedMoreData;
            }
            
            RespVet.emplace_back(input.substr(pos,bytes));
            pos=pos+bytes+2;
        }

        return RespParseStatus::ok;
    }

    //从start开始找到下一个 \r\n
    std::pair<RespParseStatus,size_t> findNextRN(std::string_view sv,size_t start){
        for(size_t i=start;i+1<sv.size();i++){
            if(sv[i]=='\r'){
                if(sv[i+1]=='\n'){
                    return {RespParseStatus::ok,i};
                }else{
                    return {RespParseStatus::error,0};
                }
                
            }
        }

        return {RespParseStatus::NeedMoreData,std::string_view::npos};
    }

    std::pair<RespParseStatus,size_t> getANum(std::string_view sv,size_t start,size_t end){
        size_t cnt=0;
        for(size_t i=start;i<=end;i++){
            if(sv[i]<'0'||sv[i]>'9'){
                return {RespParseStatus::error,0};
            }
            cnt=cnt*10+(sv[i]-'0');
        }

        return {RespParseStatus::ok,cnt};
    }

    RespParseStatus tryGetANum(const std::string& input,size_t pos,size_t* size,size_t* len){
        size_t cnt=0;
        size_t begin=pos;

        while(pos<input.size()){
            if(input[pos]>='0'&&input[pos]<='9'){
                cnt=cnt*10+(input[pos]-'0');
                ++pos;
            }else{
                if(input[pos]!='/r'){
                    return RespParseStatus::error;
                }else{
                    *len=pos-begin+1;
                    *size=cnt;
                    return RespParseStatus::ok;
                }
            }
        }

        //input最后一个是数字字符
        return RespParseStatus::NeedMoreData;
    }
private:
};


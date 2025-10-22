#ifndef CheckUpdate_H
#define CheckUpdate_H

#include "json.hpp"
#include "easylogging++.h"


#include <string>

using namespace std;
using namespace std::placeholders;
using json = nlohmann::json;

class AutoCheckUpdate
{
private:
    /* data */
public:
    AutoCheckUpdate(/* args */);
    ~AutoCheckUpdate();

public:
    bool  CheckVersionUpdate(string strUpdateUrl)
    {
        
        return true;
    }

};


#endif /* CheckUpdate_H */

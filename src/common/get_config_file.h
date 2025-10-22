#ifndef GET_CONFIG_FILE_H
#define GET_CONFIG_FILE_H

#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <fstream>

using namespace std;

inline string get_configfile_string(string a_n,string k_n,string file_path)
{
    char app_name[1024]; 
    char key_name[1024];
    string get_string="";
    ifstream config_file; //配置文件变量
    config_file.open(file_path,ios::in);

    if (config_file.is_open()== false)
    {  
       cout<<"load config file failed =="<<file_path<<endl;
       return get_string;
    }
    
    a_n = "["+a_n+"]";
    k_n = k_n+"=";
    
    bool find_a = false;
    while(!config_file.eof()) //如果没有读到文件结束就一直循环下去
    {
        if(find_a==false) config_file.getline(app_name,1024);

        if (app_name == a_n)
        {
            find_a = true;
        }

        if (find_a)
        {
            config_file.getline(key_name,1024);
            char *tempStr = strstr(key_name, k_n.c_str());

            //cout<<"load config file key_name = "<<tempStr<<endl;
            if(tempStr==nullptr) continue;
            else
            {  
                string str = key_name;
                get_string = str.substr(k_n.size(), str.length() - k_n.size()); // 核心

                //cout<<"load config file key_name = "<<get_string<<endl;
                break;
            }
        }
    }
    
    config_file.close();
    return get_string;
}

inline int get_configfile_int(string a_n,string k_n,string file_path)
{   
    return atoi(get_configfile_string(a_n,k_n,file_path).c_str());
}

inline bool get_configfile_bool(string a_n,string k_n,string file_path,bool b_default_value)
{   
    if (get_configfile_string(a_n,k_n,file_path) == "true") return true;
    if (get_configfile_string(a_n,k_n,file_path) == "false") return false;

    return b_default_value;
}


#endif /* GET_CONFIG_FILE_HPP */

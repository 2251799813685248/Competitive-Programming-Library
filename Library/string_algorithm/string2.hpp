#pragma once
#ifndef STRING_HPP_
#define STRING_HPP_
#include <list.hpp>

// using namespace std;


class string2 : public list<char>{

    public:
    char* c_str(){return data();}
    const char* c_str() const {return data();}

};


#endif /* STRING_HPP_ */
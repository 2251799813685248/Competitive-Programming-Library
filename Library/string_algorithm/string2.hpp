#pragma once
#ifndef STRING_HPP_
#define STRING_HPP_
#include <list.hpp>

namespace a1073741824{


class string2 : public list<char>{

    public:
    char* c_str(){return data();}
    const char* c_str() const {return data();}

};

}

#endif /* STRING_HPP_ */
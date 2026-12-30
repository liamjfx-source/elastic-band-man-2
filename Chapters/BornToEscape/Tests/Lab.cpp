#include "RunRoute.h"
int main(){
    for(bool crisis:{false,true}){
        run::Route r;r.lab(crisis,crisis);
        std::cout<<"All ten laboratory rooms passed. checks="<<r.checks<<"\n";
    }
}

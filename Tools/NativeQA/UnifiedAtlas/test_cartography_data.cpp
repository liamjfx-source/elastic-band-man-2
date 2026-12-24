#include <cassert>
#include <cwchar>
#include <set>
#include <string>
#include <cmath>
#include <iostream>
#define TEXT(X) L##X
#define UE_ARRAY_COUNT(X) (sizeof(X)/sizeof(X[0]))
using TCHAR=wchar_t;
using int32=int;
struct FVector { double X,Y,Z; };
#include "EBMRegionalCartographyData.inl"
int main()
{
 std::set<std::wstring> names;
 int32 n=0, total=0;
 for(const auto& R:RegionalRoutes)
 {
   assert(R.Half>=200.&&R.Half<=550.&&R.Count>=2);
   int32 distinct=0;
   for(int32 I=1;I<R.Count;++I)
   {
     const double D=std::hypot(R.Points[I].X-R.Points[I-1].X,R.Points[I].Y-R.Points[I-1].Y);
     if(D>.01)++distinct;
   }
   assert(distinct==R.Count-1);
   assert(names.emplace(R.Key).second);
   n+= std::wcsncmp(R.Category,L"Piste",5)==0;
   total+=distinct;
 }
 assert(n==10&&names.size()==36&&total>300);
 std::cout<<"CARTOGRAPHY_CPP_DATA_PASS "<<names.size()<<" routes "<<total<<" nondegenerate segments\n";
}

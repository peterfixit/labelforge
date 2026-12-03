#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <locale>
#include <stdexcept>
#include <algorithm>
namespace labelpdf {
inline std::string number(double n){std::ostringstream s;s.imbue(std::locale::classic());s<<std::fixed<<std::setprecision(6)<<n;return s.str();}
// Packed MSB-first pixels; 1=black, 0=white. Uncompressed PDF image stream.
inline std::string build29(const std::string &bits,int rows){
 constexpr int width=306,pitch=(width+7)/8;
 if(rows<150 || rows>11811 || bits.size()!=size_t(pitch)*size_t(rows))throw std::invalid_argument("Invalid 29 mm raster dimensions");
 if(std::none_of(bits.begin(),bits.end(),[](char b){return b!=0;}))throw std::invalid_argument("The print raster is blank");
 const double pw=29*72./25.4, ph=rows*72./300, iw=width*72./300;
 const std::string commands="q\n"+number(iw)+" 0 0 "+number(ph)+" "+number((pw-iw)/2)+" 0 cm\n/Im0 Do\nQ\n";
 std::vector<std::string> objects={"<< /Type /Catalog /Pages 2 0 R >>", "<< /Type /Pages /Kids [3 0 R] /Count 1 >>", "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 "+number(pw)+" "+number(ph)+"] /Resources << /XObject << /Im0 4 0 R >> >> /Contents 5 0 R >>", "<< /Type /XObject /Subtype /Image /Width 306 /Height "+std::to_string(rows)+" /ColorSpace /DeviceGray /BitsPerComponent 1 /Decode [1 0] /Length "+std::to_string(bits.size())+" >>\nstream\n"+bits+"\nendstream", "<< /Length "+std::to_string(commands.size())+" >>\nstream\n"+commands+"endstream"};
 std::string out="%PDF-1.4\n%\xe2\xe3\xcf\xd3\n"; std::vector<size_t> offsets;
 for(size_t i=0;i<objects.size();++i){offsets.push_back(out.size());out+=std::to_string(i+1)+" 0 obj\n"+objects[i]+"\nendobj\n";}
 const auto xref=out.size();out+="xref\n0 6\n0000000000 65535 f \n";
 for(auto off:offsets){std::ostringstream line;line.imbue(std::locale::classic());line<<std::setw(10)<<std::setfill('0')<<off<<" 00000 n \n";out+=line.str();}
 out+="trailer\n<< /Size 6 /Root 1 0 R >>\nstartxref\n"+std::to_string(xref)+"\n%%EOF\n";return out;
}
}

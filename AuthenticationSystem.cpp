#include "AuthenticationSystem.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <system_error>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sys/stat.h>
#endif
namespace {
const char* const storeHeader="NURSEROUTE_AUTH_V1";
bool randomBytes(unsigned char* p,int n){
#ifdef _WIN32
 return BCryptGenRandom(nullptr,p,n,BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0;
#else
 return RAND_bytes(p,n)==1;
#endif
}
bool equalHash(const unsigned char* a,const unsigned char* b,size_t n){
#ifdef _WIN32
 volatile unsigned char diff=0;for(size_t i=0;i<n;++i)diff=static_cast<unsigned char>(diff|(a[i]^b[i]));return diff==0;
#else
 return CRYPTO_memcmp(a,b,n)==0;
#endif
}
std::string toHex(const unsigned char* bytes,size_t size){
 static const char digits[]="0123456789abcdef";
 std::string result;result.reserve(size*2);
 for(size_t i=0;i<size;++i){result+=digits[bytes[i]>>4];result+=digits[bytes[i]&15];}
 return result;
}
int fromHexDigit(char c){
 if(c>='0'&&c<='9')return c-'0';
 if(c>='a'&&c<='f')return c-'a'+10;
 if(c>='A'&&c<='F')return c-'A'+10;
 return -1;
}
bool fromHex(const std::string& text,std::string& bytes){
 if(text.size()%2)return false;
 bytes.clear();bytes.reserve(text.size()/2);
 for(size_t i=0;i<text.size();i+=2){
  int high=fromHexDigit(text[i]),low=fromHexDigit(text[i+1]);
  if(high<0||low<0)return false;
  bytes+=static_cast<char>((high<<4)|low);
 }
 return true;
}
}
AuthenticationSystem::AuthenticationSystem(std::string secret,std::string path):buckets(17),pepper(std::move(secret)),storagePath(std::move(path)){
 if(storagePath.empty()||!load())throw std::runtime_error("Unable to read or validate authentication store: "+storagePath);
}
AuthenticationSystem::User* AuthenticationSystem::find(const std::string& name) const {auto* p=buckets[std::hash<std::string>{}(name)%buckets.size()].get();while(p&&p->name!=name)p=p->next.get();return p;}
bool AuthenticationSystem::hashPassword(const std::string& password,const std::array<unsigned char,16>& salt,std::array<unsigned char,32>& hash) const {
 auto secret=password+pepper;
#ifdef _WIN32
 BCRYPT_ALG_HANDLE alg=nullptr; if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG)!=0)return false;
 auto status=BCryptDeriveKeyPBKDF2(alg,reinterpret_cast<PUCHAR>(secret.data()),static_cast<ULONG>(secret.size()),const_cast<PUCHAR>(salt.data()),static_cast<ULONG>(salt.size()),210000,hash.data(),static_cast<ULONG>(hash.size()),0);BCryptCloseAlgorithmProvider(alg,0);return status==0;
#else
 return PKCS5_PBKDF2_HMAC(secret.data(),static_cast<int>(secret.size()),salt.data(),static_cast<int>(salt.size()),210000,EVP_sha256(),static_cast<int>(hash.size()),hash.data())==1;
#endif
}
bool AuthenticationSystem::load(){
 std::ifstream input(storagePath,std::ios::binary);
 if(!input){
  std::error_code ec;
  return !std::filesystem::exists(storagePath,ec)&&!ec;
 }
 std::string line;
 if(!std::getline(input,line)||line!=storeHeader)return false;
 while(std::getline(input,line)){
  if(line.empty())return false;
  std::istringstream row(line);
  std::string nameHex,saltHex,hashHex,failuresText,lockedText,extra;
  if(!std::getline(row,nameHex,'|')||!std::getline(row,saltHex,'|')||!std::getline(row,hashHex,'|')||
     !std::getline(row,failuresText,'|')||!std::getline(row,lockedText,'|')||std::getline(row,extra,'|'))return false;
  std::string nameBytes,saltBytes,hashBytes;
  if(nameHex.empty()||!fromHex(nameHex,nameBytes)||nameBytes.empty()||!fromHex(saltHex,saltBytes)||
     !fromHex(hashHex,hashBytes)||saltBytes.size()!=16||hashBytes.size()!=32||
     (lockedText!="0"&&lockedText!="1"))return false;
  int failures=-1;
  std::istringstream count(failuresText);
  char trailing=0;
  if(!(count>>failures)||count.get(trailing)||failures<0||failures>3||find(nameBytes))return false;
  auto user=std::make_unique<User>();
  user->name=std::move(nameBytes);
  std::copy(saltBytes.begin(),saltBytes.end(),user->salt.begin());
  std::copy(hashBytes.begin(),hashBytes.end(),user->hash.begin());
  user->failures=failures;user->locked=lockedText=="1";
  auto& bucket=buckets[std::hash<std::string>{}(user->name)%buckets.size()];
  user->next=std::move(bucket);bucket=std::move(user);
 }
 return input.eof();
}
bool AuthenticationSystem::save() const {
 std::array<unsigned char,8> suffix{};
 if(!randomBytes(suffix.data(),static_cast<int>(suffix.size())))return false;
 const std::string temporary=storagePath+"."+toHex(suffix.data(),suffix.size())+".tmp";
 {
  std::ofstream output(temporary,std::ios::binary|std::ios::trunc);
  if(!output)return false;
  output<<storeHeader<<'\n';
  for(const auto& head:buckets){
   for(auto* user=head.get();user;user=user->next.get()){
    output<<toHex(reinterpret_cast<const unsigned char*>(user->name.data()),user->name.size())<<'|'
      <<toHex(user->salt.data(),user->salt.size())<<'|'<<toHex(user->hash.data(),user->hash.size())<<'|'
      <<user->failures<<'|'<<(user->locked?1:0)<<"|\n";
   }
  }
  output.flush();
  if(!output){output.close();std::remove(temporary.c_str());return false;}
  output.close();
  if(!output){std::remove(temporary.c_str());return false;}
 }
#ifdef _WIN32
 if(!MoveFileExA(temporary.c_str(),storagePath.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
  std::remove(temporary.c_str());return false;
 }
#else
 if(chmod(temporary.c_str(),S_IRUSR|S_IWUSR)!=0||std::rename(temporary.c_str(),storagePath.c_str())!=0){
  std::remove(temporary.c_str());return false;
 }
#endif
 return true;
}
std::string AuthenticationSystem::registerUser(const std::string& name,const std::string& password){
 if(name.empty()||name.find_first_not_of(" \t\r\n")==std::string::npos)return "Username cannot be empty";
 if(find(name))return "Username already exists";
 bool upper=false,lower=false,digit=false,symbol=false;for(unsigned char c:password){upper|=std::isupper(c)!=0;lower|=std::islower(c)!=0;digit|=std::isdigit(c)!=0;symbol|=std::ispunct(c)!=0;}
 if(password.size()<12||!upper||!lower||!digit||!symbol)return "Password needs 12 characters, uppercase, lowercase, digit and symbol";
 auto u=std::make_unique<User>();u->name=name;if(!randomBytes(u->salt.data(),static_cast<int>(u->salt.size()))||!hashPassword(password,u->salt,u->hash))return "Cryptographic operation failed";
 auto& bucket=buckets[std::hash<std::string>{}(name)%buckets.size()];u->next=std::move(bucket);bucket=std::move(u);
 if(!save()){bucket=std::move(bucket->next);return "Unable to save authentication store";}
 return {};
}
bool AuthenticationSystem::loginUser(const std::string& name,const std::string& password){
 error.clear();
 auto* u=find(name);std::array<unsigned char,16> dummy{};std::array<unsigned char,32> hash{};
 bool ok=hashPassword(password,u?u->salt:dummy,hash);
 if(!ok){error="Password hashing failed";return false;}
 if(!u||u->locked)return false;
 const int oldFailures=u->failures;const bool oldLocked=u->locked;
 if(equalHash(hash.data(),u->hash.data(),hash.size()))u->failures=0;
 else {if(++u->failures>=3)u->locked=true;}
 if(!save()){u->failures=oldFailures;u->locked=oldLocked;error="Unable to save authentication store";return false;}
 return equalHash(hash.data(),u->hash.data(),hash.size());
}
bool AuthenticationSystem::unlockUser(const std::string& name){
 error.clear();auto* u=find(name);if(!u)return false;
 const int oldFailures=u->failures;const bool oldLocked=u->locked;
 u->locked=false;u->failures=0;
 if(!save()){u->failures=oldFailures;u->locked=oldLocked;error="Unable to save authentication store";return false;}
 return true;
}

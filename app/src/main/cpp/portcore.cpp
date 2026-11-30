#include <jni.h>
#include <sstream>
extern "C" JNIEXPORT jstring JNICALL Java_org_ps2port_tekken5_MainActivity_nativeInspect(JNIEnv* env,jobject,jobjectArray entries) {
 std::ostringstream out; const jsize count=entries?env->GetArrayLength(entries):0;
 out<<"Native file inventory\nEntries: "<<count<<"\n\n";
 for(jsize i=0;i<count;++i){auto item=static_cast<jstring>(env->GetObjectArrayElement(entries,i));const char* chars=item?env->GetStringUTFChars(item,nullptr):nullptr;if(chars){out<<"- "<<chars<<"\n";env->ReleaseStringUTFChars(item,chars);}if(item)env->DeleteLocalRef(item);}
 out<<"\nPrototype only: executable analysis and translation are not implemented.";
 return env->NewStringUTF(out.str().c_str());
}
#include <CoreMIDI/CoreMIDI.h>
#include <stdio.h>
int main(void){
 MIDIClientRef client=0;
 OSStatus err=MIDIClientCreate(CFSTR("Tracks endpoint check"),NULL,NULL,&client);
 if(err){printf("CoreMIDI status %d\n",(int)err);return 1;}
 for(int dir=0;dir<2;dir++){
 ItemCount n=dir?MIDIGetNumberOfDestinations():MIDIGetNumberOfSources();
 printf("%s %lu\n",dir?"outputs":"inputs",(unsigned long)n);
 for(ItemCount i=0;i<n;i++){
 MIDIEndpointRef e=dir?MIDIGetDestination(i):MIDIGetSource(i);
 CFStringRef name=NULL;
 if(!MIDIObjectGetStringProperty(e,kMIDIPropertyDisplayName,&name)&&name){
 char buf[512];if(CFStringGetCString(name,buf,sizeof buf,kCFStringEncodingUTF8))puts(buf);
 CFRelease(name);
 }
 }}
 MIDIClientDispose(client);return 0;
}

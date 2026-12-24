/* macOS only. Read cached USB configuration without opening or claiming interfaces. */
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/usb/IOUSBLib.h>
#include <stdio.h>
int main(void){
 io_iterator_t it;
 if(IOServiceGetMatchingServices(kIOMainPortDefault,IOServiceMatching("IOUSBHostDevice"),&it))return 1;
 io_service_t s;
 while((s=IOIteratorNext(it))){
 io_name_t name;
 if(IORegistryEntryGetName(s,name)||strcmp(name,"Circuit Tracks"))continue;
 IOCFPlugInInterface **p=NULL; SInt32 score;
 int r=IOCreatePlugInInterfaceForService(s,kIOUSBDeviceUserClientTypeID,kIOCFPlugInInterfaceID,&p,&score);
 if(r||!p){fprintf(stderr,"plugin %x\n",r);return 2;}
 IOUSBDeviceInterface **dev=NULL;
 if((*p)->QueryInterface(p,CFUUIDGetUUIDBytes(kIOUSBDeviceInterfaceID),(LPVOID*)&dev)||!dev)return 3;
 IOUSBConfigurationDescriptorPtr cfg=NULL;
 r=(*dev)->GetConfigurationDescriptorPtr(dev,0,&cfg);
 if(r||!cfg){fprintf(stderr,"descriptor %x\n",r);return 4;}
 for(unsigned i=0;i<cfg->wTotalLength;i++)printf("%02x",((unsigned char*)cfg)[i]);
 puts("");return 0;
 }
 return 5;
}

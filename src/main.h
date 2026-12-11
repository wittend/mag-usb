//=========================================================================
// main.h
//
// An interface for the RM3100 3-axis magnetometer from PNI Sensor Corp.
//
// Author:      David Witten, KD0EAG
// Date:        December 18, 2023
// License:     GPL 3.0
// Note:        replaces i2c.c (using file system calls to read(), write(), etc.
//              with calls to pigpio. 
//              Also adding callbacks on GPIO27 for PPS rising edge.
//=========================================================================
#ifndef SWX3100MAIN_h
#define SWX3100MAIN_h

#include <stdint.h>
#include <sys/types.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/time.h>
#include <limits.h>
#include "MCP9808.h"

#ifndef TRUE
    #define TRUE  1
#endif
#ifndef FALSE
    #define FALSE 0
#endif

//------------------------------------------
// Debugging output
//------------------------------------------
#define __DEBUG             TRUE
#define CONSOLE_OUTPUT      TRUE

//------------------------------------------
// Pi specific stuff
//------------------------------------------
#define USE_WAITFOREDGE     FALSE
#define FOR_GRAPE2          FALSE

//------------------------------------------
// ic stuff
//------------------------------------------
#define USE_PIGPIO          FALSE
#define USE_LGPIO           FALSE
#define USE_RGPIO           FALSE
#define USE_POLOLU          TRUE

#define USE_PIPES           TRUE
//#undef USE_PIPES             FALSE
#define USE_PTHREADS         TRUE

#if(USE_PIGPIO)
    #include "pigpio.h"
#endif
#if(USE_LGPIO)
    #include "lgpio.h"
#endif
#if(USE_POLOLU)
    #include "i2c-pololu.h"
#endif
#if(USE_RGPIO)
    #include "rgpio.h"
#endif

//------------------------------------------
// Macros and runtime options.
//------------------------------------------
#define OUTPUT_PRINT        stdout
#define OUTPUT_ERROR        stderr
#define PPS_TIMEOUTSECS     2.0

#ifndef MAG_USB_VERSION
    #define MAG_USB_VERSION "0.1.0"
#endif
#define UTCBUFLEN           64
#define MAXPATHBUFLEN       PATH_MAX
#define XYZ_BUFLEN          9

#define POLL                0
#define CMM                 1

//------------------------------------------
// Control Parameter List struct
//------------------------------------------
typedef struct tag_pList
{
    int fd;
    char *portpath;
//#if(USE_POLOLU)
    int use_I2C_converter;
    i2c_pololu_adapter *adapter;
//#else
    int i2cBusNumber;
//#endif
    int checkPololuAdaptor;
    int scanI2CBUS;
    int checkTempSensor;
    int checkMagSensor;

    int ppsHandle;
    unsigned edge_cb_id;
    
    unsigned magHandle;
    int  magAddr;
    uint8_t magRevId;
    int mag_translate_x;
    int mag_translate_y;
    int mag_translate_z;

    unsigned remoteTempHandle;
    int  remoteTempAddr;

    int  doBistMask;

    int  cc_x;
    int  cc_y;
    int  cc_z;

    double x_gain;      // counts per uT, derived from the cycle count
    double y_gain;
    double z_gain;

    int32_t XYZ[9];

    int  TMRCRate;
    int  CMMSampleRate;
    int  samplingMode;
    int  NOSRegValue;
    int  DRDYdelay;
    int  readBackCCRegs;

    int  tsMilliseconds;
    int  usePipes;
    int  write_logs;
    int  create_log_path_if_empty;
    int  useWebSocket;
    int  webSocketPort;

    char *maintainer;
    char *maintainer_email;
    char *node_id;
    char *Version;
    char *pipeInPath;
    char *pipeOutPath;
    char *log_output_path;
    char *webSocketBindAddr;
    char *latitude;
    char *longitude;
    char *elevation;
    char *grid_square;

    int   mqtt_enable;
    char *mqtt_broker_address;
    int   mqtt_broker_port;
    char *mqtt_username;
    char *mqtt_password;
    char *mqtt_topic_prefix;   // e.g. "hamsci/mag"; station topics are built from it and node_id
    char *mqtt_topic;          // <prefix>/<node_id>/data, built at connect
    char *mqtt_command_topic;  // <prefix>/<node_id>/data/command
    char *mqtt_config_topic;   // <prefix>/<node_id>/config
    char *mqtt_client_id;
    int   mqtt_use_tls;
    char *mqtt_ca_file;
    struct mqtt_client *mqtt;

    int  pipeInFd;
    int  pipeOutFd;

    int  showSettingsOnly; // if set by -O, print settings and exit
 } pList;

//------------------------------------------
// Prototypes
//------------------------------------------
int  main(int argc, char** argv);
char *formatOutput(pList *p);
void* read_sensors(void* arg);
void* print_data(void* arg);
void* signal_handler_thread(void* arg);
double readTemp(pList *p);
void showErrorMsg(int temp);
void setProgramDefaults(pList *p);
void showSettings(pList *p);
void readCycleCountRegs(pList *p);
void setCycleCountRegs(pList *p);
int  setNOSReg(pList *p);
double getCCGainEquiv(unsigned short CCVal);

long currentTimeMillis(void);
struct tm *getUTC(void);
int setupPipes(pList *p);

#endif //SWX3100MAIN_h

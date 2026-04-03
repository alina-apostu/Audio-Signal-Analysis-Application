/**************************************************************************/
/* LabWindows/CVI User Interface Resource (UIR) Include File              */
/*                                                                        */
/* WARNING: Do not add to, delete from, or otherwise modify the contents  */
/*          of this include file.                                         */
/**************************************************************************/

#include <userint.h>

#ifdef __cplusplus
    extern "C" {
#endif

     /* Panels and Controls: */

#define  FREQ_PANEL                       1       /* callback function: OnFreqPanel */
#define  FREQ_PANEL_FREQ_SWITCH           2       /* control type: binary, callback function: OnSwitchPanelCB */
#define  FREQ_PANEL_TEXTMSG               3       /* control type: textMsg, callback function: (none) */
#define  FREQ_PANEL_GRAPH_SIGNAL_FILTER   4       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_GRAPH_SPECTRUM_FILTER 5       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_GRAPH_SIGNAL          6       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_GRAPH_SPECTRUM        7       /* control type: graph, callback function: (none) */
#define  FREQ_PANEL_DIMENSIUNE_F2         8       /* control type: ring, callback function: OnDimWindow2 */
#define  FREQ_PANEL_POWER_PEAK            9       /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_FREQ_PEAK             10      /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_INDEX                 11      /* control type: numeric, callback function: (none) */
#define  FREQ_PANEL_START_STOP_TIMER      12      /* control type: textButton, callback function: OnStopDebuggingTimer */
#define  FREQ_PANEL_TIMER                 13      /* control type: timer, callback function: OnTimer */
#define  FREQ_PANEL_FILTER_S              14      /* control type: ring, callback function: (none) */
#define  FREQ_PANEL_WINDOW_S              15      /* control type: ring, callback function: (none) */

#define  MAIN_PANEL                       2       /* callback function: OnMainPanel */
#define  MAIN_PANEL_GRAPH_RAW_DATA        2       /* control type: graph, callback function: (none) */
#define  MAIN_PANEL_GRAPH_FILTERED_DATA   3       /* control type: graph, callback function: (none) */
#define  MAIN_PANEL_COMMANDBUTTON_PREV    4       /* control type: command, callback function: OnPrevSegm */
#define  MAIN_PANEL_COMMANDBUTTON_NEXT    5       /* control type: command, callback function: OnNextSegm */
#define  MAIN_PANEL_TIP_FILTRU            6       /* control type: ring, callback function: OnChooseFilter */
#define  MAIN_PANEL_APLICA_FILTRU         7       /* control type: command, callback function: OnApplyFilter */
#define  MAIN_PANEL_COMMANDBUTTON_LOAD_W  8       /* control type: command, callback function: OnLoadButtonCB */
#define  MAIN_PANEL_MEDIE                 9       /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_TEXTMSG_INTERVAL      10      /* control type: textMsg, callback function: (none) */
#define  MAIN_PANEL_MIN                   11      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_MAX                   12      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_INDEX_MIN             13      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_INDEX_MAX             14      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_DISPERSIE             15      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_MEDIANA               16      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_NR_TR_0               17      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_ALPHA                 18      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_DIMENSIUNE_F          19      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_SKEWNESS              20      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_KURTOSIS              21      /* control type: numeric, callback function: (none) */
#define  MAIN_PANEL_START                 22      /* control type: numeric, callback function: OnStart */
#define  MAIN_PANEL_STOP                  23      /* control type: numeric, callback function: OnStop */
#define  MAIN_PANEL_GRAPH_HIST            24      /* control type: graph, callback function: (none) */
#define  MAIN_PANEL_DERIV                 25      /* control type: command, callback function: OnDeriv */
#define  MAIN_PANEL_WAVE_SWITCH           26      /* control type: binary, callback function: OnSwitchPanelCB */
#define  MAIN_PANEL_TEXTMSG               27      /* control type: textMsg, callback function: (none) */


     /* Control Arrays: */

          /* (no control arrays in the resource file) */


     /* Menu Bars, Menus, and Menu Items: */

          /* (no menu bars in the resource file) */


     /* Callback Prototypes: */

int  CVICALLBACK OnApplyFilter(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnChooseFilter(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnDeriv(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnDimWindow2(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnFreqPanel(int panel, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnLoadButtonCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnMainPanel(int panel, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnNextSegm(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnPrevSegm(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnStart(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnStop(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnStopDebuggingTimer(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnSwitchPanelCB(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);
int  CVICALLBACK OnTimer(int panel, int control, int event, void *callbackData, int eventData1, int eventData2);


#ifdef __cplusplus
    }
#endif
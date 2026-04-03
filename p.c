#include <advanlys.h>
#include <utility.h>
#include <formatio.h>
#include <ansi_c.h>
#include <cvirte.h>		
#include <userint.h>
#include "p.h"

static int panelHandle;//pentru wavePanel, care este MAIN_PANEL, et1, analiza in domeniul timp
static int freqPanelHandle;//analiza in domeniul frecventa, et2

int main (int argc, char *argv[])
{
	if (InitCVIRTE (0, argv, 0) == 0)
		return -1;	/* out of memory */
	if ((panelHandle = LoadPanel (0, "p.uir", MAIN_PANEL)) < 0)
		return -1;
	
	if ((freqPanelHandle = LoadPanel (0, "p.uir", FREQ_PANEL)) < 0)
		return -1;
	DisplayPanel (panelHandle);
	RunUserInterface ();
	DiscardPanel (panelHandle);
	return 0;
}


//==============================================================================
// Constants
#define SAMPLE_RATE		0
#define NPOINTS			1
#define MEDIERE         0
#define IORDER          1
#define PEAK_THRESHOLD  20000
#define DERIVARE        2

#define FREQ_SPAN       7//et2
#define RIPPLE_DB       0.5   // stabileste cât de mari sunt oscilatiile pe care filtrul le introduce în semnalul (dB),cu cat este mai mare, devine mai brusca trecerea(ceea ce e bine), dar oscilatiile din banda de trecere devin mai mari et2
#define FILTER_ORDER    8    // ordinul, eficienta filtrului, et2
#define STOP_BAND_ATTEN_DB 40 //cat de mult este redus semnalul in frecventele care se alfa in afara benzii de trecere, cu  cat este mai mare, tranzitia de la varf la banda de trecere va fi mai lina(noi vrem sa fie cat mai abrupta), et2
//40 db ->zgomotul va fi de 100 de ori mai mic fata de semnalul util

//................

//==============================================================================
// Global variables
int waveInfo[2]; //waveInfo[0] = sampleRate
				 //waveInfo[1] = number of elements
double sampleRate = 0.0;
int npoints = 0;
double *waveData = 0;
int displayPoints=0;
int currentSegm=0;
int sampleSegm=256;
double *filteredSignal=0;
double *derivatedSignal=0;

int numberPointsFFT = 1024; // numarul de puncte pentru FFT,et2
double *windowData = NULL; // pentru fereastra,et2
double *spectrumData = NULL; // spectrul calculat,et2
static int fftIndex = 0;//et2
int factor = 8; //  downsampling cu factor de 8 pt fs = 44100 Hz, deoarece spectrul contine componente mai mici de fs/16=2756 Hz, et2

//...................



//...................

//free(waveData);

void FilterIOrder(double *signal, double *filteredSignal, int npoints, double alpha) 
{
	if(signal==0 || filteredSignal==0)
		return;
    filteredSignal[0] = signal[0]; //initializare
    
    for (int i = 1; i < npoints; i++) {
        filteredSignal[i] = (1 - alpha) * filteredSignal[i - 1] + alpha * signal[i];
    }
}

void Mediere(double *signal, double *filteredSignal, int npoints, int numberOfElements)//numberOfElements sau fereastra
{
	if(signal==0 || filteredSignal==0)
		return;
	
    double sum=0.0;
	
    for(int i=0;i<npoints;i++)
    {
        sum += signal[i];
        if (i>=numberOfElements)
            sum -= signal[i - numberOfElements];
        filteredSignal[i] =sum/((i<numberOfElements)?(i+1):numberOfElements);
    }
}


int ZeroCrossings(double *signal, int npoints)
{
    int crossings = 0;
    for (int i = 1; i < npoints; i++)
    {
        if ((signal[i - 1] > 0 && signal[i] < 0) || (signal[i - 1] < 0 && signal[i] > 0) ||signal[i-1]==0)
        {
            crossings++;
        }
    }
    return crossings;
}


void Envelope(double* signal, int NrOfElements)
{
	double* peakY = 0;
	double* peakX = 0;
	
	double* peakSecondDerivatives = 0;
	int peakCount = 0;
	PeakDetector (signal, NrOfElements, PEAK_THRESHOLD, 3, DETECT_PEAKS, ANALYSIS_TRUE, ANALYSIS_TRUE, &peakCount, &peakX, &peakY, &peakSecondDerivatives);
	FreeAnalysisMem(peakSecondDerivatives);
	PlotXY(panelHandle, MAIN_PANEL_GRAPH_RAW_DATA, peakX, peakY, peakCount, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_CYAN);
	FreeAnalysisMem(peakY); FreeAnalysisMem(peakX); peakCount = 0;
	
	PeakDetector (signal,  NrOfElements, -PEAK_THRESHOLD, 3, DETECT_VALLEYS, ANALYSIS_TRUE, ANALYSIS_TRUE, &peakCount, &peakX, &peakY, &peakSecondDerivatives);
	FreeAnalysisMem(peakSecondDerivatives);
	PlotXY(panelHandle, MAIN_PANEL_GRAPH_RAW_DATA, peakX, peakY, peakCount, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_YELLOW);
	FreeAnalysisMem(peakY); FreeAnalysisMem(peakX);  peakCount = 0;
}


void SkewnessKurtosis(int panel,  double* filtered)
{
	 if (waveData==NULL||filtered==NULL)
        return;  
	 
	int startIndx=currentSegm*(int)sampleRate;
	int pointsPerSec=(int)sampleRate;
	
	if(startIndx+pointsPerSec>displayPoints)
		pointsPerSec=displayPoints-startIndx;
	
	//stergem graf anterior al semnalului filtrat
    DeleteGraphPlot(panel, MAIN_PANEL_GRAPH_FILTERED_DATA, -1, VAL_DELAYED_DRAW);
	
	//afisare pe graf semnal filtrat
	PlotY(panel, MAIN_PANEL_GRAPH_FILTERED_DATA, &filtered[startIndx], pointsPerSec, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);

	
	
	
	double skewness, kurtosis;
	int numSamples;
	if(pointsPerSec<256)
	{
		numSamples=pointsPerSec;
	}
	else
		numSamples=256;
	
	Moment(&filtered[startIndx], numSamples,3, &skewness);
	Moment(&filtered[startIndx], numSamples,4, &kurtosis);
	
	SetCtrlVal(panel, MAIN_PANEL_SKEWNESS, skewness);
	SetCtrlVal(panel, MAIN_PANEL_KURTOSIS, kurtosis);
	
	int bitmapID;
	char fileName[256];
	
	GetCtrlDisplayBitmap(panel, MAIN_PANEL_GRAPH_RAW_DATA, 1, &bitmapID);
	sprintf(fileName, "C:\\Users\\Alina\\facultate\\apd_p\\capturi\\raw_seg_%d.jpg", currentSegm+1);
	SaveBitmapToJPEGFile(bitmapID,fileName, JPEG_PROGRESSIVE,100);
	DiscardBitmap(bitmapID);
	
	GetCtrlDisplayBitmap(panel, MAIN_PANEL_GRAPH_FILTERED_DATA, 1, &bitmapID);
	sprintf(fileName, "C:\\Users\\Alina\\facultate\\apd_p\\capturi\\filtered_seg_%d.jpg", currentSegm+1);
	SaveBitmapToJPEGFile(bitmapID,fileName, JPEG_PROGRESSIVE,100);
	DiscardBitmap(bitmapID);
	
	
	
}


int CVICALLBACK OnLoadButtonCB (int panel, int control, int event,
								void *callbackData, int eventData1, int eventData2)
{
	
	switch (event)
	{
		case EVENT_COMMIT:
			//executa script python pentru conversia unui fisierului .wav in .txt
			LaunchExecutable("python main.py");
			
			//astept sa fie generate cele doua fisiere (modificati timpul daca este necesar
			Delay(4);
			
			//incarc informatiile privind rata de esantionare si numarul de valori
			FileToArray("wafeInfo.txt", waveInfo, VAL_INTEGER, 2, 1, VAL_GROUPS_TOGETHER, VAL_GROUPS_AS_COLUMNS, VAL_ASCII);
			sampleRate = waveInfo[SAMPLE_RATE];
			npoints = waveInfo[NPOINTS];
			
			//daca fisierul este mai mare de 10s, se retin primele 6s
			double durata=(double)npoints/sampleRate;
			displayPoints=npoints;
			
			if(durata>10.0)
			{
				displayPoints=(int)(6.0*sampleRate);//nr. de esantioare corespunzator pentru primele 6s
			}
				
			//alocare memorie pentru numarul de puncte
			waveData = (double *) calloc(displayPoints, sizeof(double));
			
			//incarcare din fisierul .txt in memorie (vector)
			FileToArray("waveData.txt", waveData, VAL_DOUBLE, displayPoints, 1, VAL_GROUPS_TOGETHER, VAL_GROUPS_AS_COLUMNS, VAL_ASCII);
			
			
			//anvelopare
			Envelope(waveData, displayPoints);
			
			//afisare pe grapf
			PlotY(panel, MAIN_PANEL_GRAPH_RAW_DATA, waveData, displayPoints, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			
			
			
			
			
					
			//val min, max si index min, index max
			double minVal, maxVal;
		    int minIndex, maxIndex;
			MaxMin1D (waveData,displayPoints, &maxVal, &maxIndex, &minVal, &minIndex);
		    
		    
			SetCtrlVal(panel, MAIN_PANEL_MIN, minVal);
		    SetCtrlVal(panel, MAIN_PANEL_MAX, maxVal);
		    SetCtrlVal(panel, MAIN_PANEL_INDEX_MIN, minIndex);
		    SetCtrlVal(panel, MAIN_PANEL_INDEX_MAX, maxIndex);
			
			//medie, dispersie
			double mean, dispersie, devStandard;
			StdDev(waveData, displayPoints, &mean, &devStandard);
		    SetCtrlVal(panel, MAIN_PANEL_MEDIE, mean);
			dispersie=devStandard*devStandard;
		    SetCtrlVal(panel, MAIN_PANEL_DISPERSIE, dispersie);
			
			//mediana
			double median;
		    Median(waveData, displayPoints, &median);
		    SetCtrlVal(panel, MAIN_PANEL_MEDIANA, median);
			
			//nr trecerri prin 0
			int zeroCrossings = ZeroCrossings(waveData, displayPoints);
		    SetCtrlVal(panel, MAIN_PANEL_NR_TR_0, zeroCrossings);
			
			
			//histograma
			int nbins=sqrt(displayPoints);
			double binSize=(maxVal-minVal)/nbins;
			int *histDataArray=(int*) calloc(nbins, sizeof(int));
			double *histX=(double*) calloc(nbins, sizeof(double));
			if(histDataArray !=0 && histX!=0)
				Histogram(waveData, displayPoints, minVal, maxVal, histDataArray, histX, binSize);
			PlotXY(panel, MAIN_PANEL_GRAPH_HIST, histX, histDataArray, nbins, VAL_DOUBLE, VAL_INTEGER, VAL_VERTICAL_BAR, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
			
			if(histDataArray !=0 && histX !=0)
			{
				free(histDataArray);
				free(histX);
			}
			
			break;
	}
	return 0;
}





int CVICALLBACK OnApplyFilter (int panel, int control, int event,
							   void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int filterType;
			GetCtrlVal(panel, MAIN_PANEL_TIP_FILTRU, &filterType);
			
			if (filteredSignal != NULL)
			{
    			free(filteredSignal);
    			filteredSignal = NULL;
			}
			
			filteredSignal= (double *) calloc(displayPoints, sizeof(double));
			if(!filteredSignal)
				return -1;
			switch (filterType)
			{
				case MEDIERE:
					
					int dimension;
					GetCtrlVal(panel, MAIN_PANEL_DIMENSIUNE_F, &dimension);
					Mediere(waveData, filteredSignal,displayPoints,dimension);
					
					break;
				case IORDER:
					
					double alpha;
					GetCtrlVal(panel, MAIN_PANEL_ALPHA, &alpha);
					FilterIOrder(waveData,filteredSignal,displayPoints,alpha);
					 
					break;
					
				case DERIVARE:
					double finalCondition[1] = {0};
					DifferenceEx (waveData, displayPoints, 1.0, 0, 0, finalCondition, 1, DIFF_FORWARD,filteredSignal);
					 
					break;
					
				default:
					break;
			}
			
			
			
			//currentSegm = 0;   
            SkewnessKurtosis(panel, filteredSignal);
		

			break;
	}
	return 0;
}

int CVICALLBACK OnChooseFilter (int panel, int control, int event,
								void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int filterType;
			GetCtrlVal(panel, MAIN_PANEL_TIP_FILTRU, &filterType);
			
			switch (filterType)
			{
				case MEDIERE:
					
					SetCtrlAttribute(panel, MAIN_PANEL_ALPHA , ATTR_DIMMED, 1);
					SetCtrlAttribute(panel, MAIN_PANEL_DIMENSIUNE_F , ATTR_DIMMED, 0);
					
					break;
				case IORDER:
					
					SetCtrlAttribute(panel, MAIN_PANEL_ALPHA , ATTR_DIMMED, 0);
					SetCtrlAttribute(panel, MAIN_PANEL_DIMENSIUNE_F , ATTR_DIMMED, 1);
					
					break;
				
				case DERIVARE:
					
					SetCtrlAttribute(panel, MAIN_PANEL_ALPHA , ATTR_DIMMED, 1);
					SetCtrlAttribute(panel, MAIN_PANEL_DIMENSIUNE_F , ATTR_DIMMED, 1);
					
					break;
				default:
					break;
			}

			break;
	}
	return 0;
}


int CVICALLBACK OnPrevSegm (int panel, int control, int event,
							void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			if(currentSegm>0)
				currentSegm--;
			
			
			int startValue = currentSegm ;
            int stopValue = (currentSegm + 1) ; 

            SetCtrlVal(panel, MAIN_PANEL_START, startValue);
            SetCtrlVal(panel, MAIN_PANEL_STOP, stopValue);
			SkewnessKurtosis(panel, filteredSignal);

			break;
	}
	return 0;
}

int CVICALLBACK OnNextSegm (int panel, int control, int event,
							void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int maxSegm=displayPoints/(int)sampleRate;
			
			if(currentSegm<maxSegm-1)
				currentSegm++;
			
			
			int startValue = currentSegm ;
            int stopValue = (currentSegm + 1) ;

            
            SetCtrlVal(panel, MAIN_PANEL_START, startValue);
            SetCtrlVal(panel, MAIN_PANEL_STOP, stopValue);
			SkewnessKurtosis(panel, filteredSignal);

			break;
	}
	return 0;
}

int CVICALLBACK OnStop (int panel, int control, int event,
						void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			
			int startV, stopV;
			int stopMin=1, stopMax=6;
			
			GetCtrlVal(panel, MAIN_PANEL_START, &startV);
			GetCtrlVal(panel, MAIN_PANEL_STOP, &stopV);
			
			if(stopV<stopMin || stopV>stopMax)
			{	MessagePopup("Eroare", "Valoarea Stop trebuie sa fie între 1 si 6 secunde.");
				SetCtrlVal(panel, MAIN_PANEL_STOP, startV+1);
			}
			else if(stopV <= startV)
			{
				MessagePopup("Eroare", "Valoarea Stop trebuie sa fie mai mare decat cea Start.");
				SetCtrlVal(panel, MAIN_PANEL_STOP, startV + 1);
			}
			else if(stopV -startV!=1)
			{
				MessagePopup("Eroare", "Afisarea grafica trebuie sa fie realizata pe intervale de timp de 1 secunda.");
				SetCtrlVal(panel, MAIN_PANEL_STOP, startV + 1);
			}
			
			currentSegm = startV;
			SkewnessKurtosis(panel,  filteredSignal);
				

			break;
	}
	return 0;
}

int CVICALLBACK OnStart (int panel, int control, int event,
						 void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int startV;
			int startMin=0, startMax=5;
			
			GetCtrlVal(panel, MAIN_PANEL_START, &startV);
			if(startV<startMin || startV>startMax)
			{	MessagePopup("Eroare", "Valoarea Start trebuie sa fie între 0 si 5 secunde.");
			 	startV=startMin;
				SetCtrlVal(panel, MAIN_PANEL_START,  startV);
				SetCtrlVal(panel, MAIN_PANEL_STOP, startV+1);
			}
			else
			{
				SetCtrlVal(panel, MAIN_PANEL_STOP, startV+1);
			}
			currentSegm = startV;
			SkewnessKurtosis(panel,  filteredSignal);
			

			break;
	}
	return 0;
}

int CVICALLBACK OnDeriv (int panel, int control, int event,
						 void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			if (filteredSignal == NULL)
			{
				MessagePopup("Eroare", "Semnalul nu a fost filtrat. Aplicati un filtru înainte de a aplica derivata.");
				return 0;
			}
			derivatedSignal = (double *) calloc(displayPoints, sizeof(double));
			if (!derivatedSignal)
				return -1;
			
			double finalCondition[1] = {0}; 
			DifferenceEx(filteredSignal, displayPoints, 1.0, 0, 0, finalCondition, 1, DIFF_FORWARD, derivatedSignal);
			SkewnessKurtosis(panel,  derivatedSignal);

			break;
	}
	return 0;
}

int CVICALLBACK OnMainPanel (int panel, int event, void *callbackData,
							 int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_GOT_FOCUS:

			break;
		case EVENT_LOST_FOCUS:

			break;
		case EVENT_CLOSE:
			
			if (waveData != NULL) {
                free(waveData); // eliberam memoria pentru waveData
                waveData = NULL;
            }
            if (filteredSignal != NULL) {
                free(filteredSignal); 
                filteredSignal = NULL;
            }
			
			if (derivatedSignal != NULL) {
                free(derivatedSignal); 
                derivatedSignal = NULL;
            }
			QuitUserInterface(0);

			break;
	}
	return 0;
}





/******************************ETAPA 2******************************************************/




int CVICALLBACK OnSwitchPanelCB (int panel, int control, int event,
								 void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			if(panel == panelHandle)//panou wave--->>panou frequency
			{
				SetCtrlVal(freqPanelHandle,FREQ_PANEL_FREQ_SWITCH, 1);
				DisplayPanel(freqPanelHandle);
				HidePanel(panel);
				
				if (waveData!=NULL)
                {
                    SetCtrlAttribute(freqPanelHandle, FREQ_PANEL_TIMER, ATTR_INTERVAL, 5.0); 
                    SetCtrlAttribute(freqPanelHandle, FREQ_PANEL_TIMER, ATTR_ENABLED, 1); //activez timerul
                }
				else
				{
					MessagePopup("Eroare", "Trebuie sa incarcati fisierul .wav!");
				}
			}
			else//panou frequency-->>panou wave
			{
				SetCtrlVal(panelHandle, MAIN_PANEL_WAVE_SWITCH , 0);
				DisplayPanel(panelHandle);
				HidePanel(panel);
				//oprim timerul cand iesim din panelul de frecventa
				SetCtrlAttribute(freqPanelHandle, FREQ_PANEL_TIMER, ATTR_ENABLED, 0);
				SetCtrlVal(freqPanelHandle, FREQ_PANEL_START_STOP_TIMER,0);//pun pe off butonul de stop timer pt debugging
			}

			break;
	}
	return 0;
}

int CVICALLBACK OnFreqPanel (int panel, int event, void *callbackData,
							 int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_GOT_FOCUS:

			break;
		case EVENT_LOST_FOCUS:

			break;
		case EVENT_CLOSE:
			QuitUserInterface(0);

			break;
	}
	return 0;
}


void CalculateSpectrum(int panel, double *inputData, int numPoints) 
{
	//SPECTRU INAINTE DE FILTRARE
	
    double fs_new = sampleRate/factor; // deci fs_new=44100/8=5512,5 si frecv_max_vizibila=fs_new/2=2756(teorema Nyquist)
	//fs_new=noua frecventa de esantionare dupa downsampling cu factor de 4
    
    double *downsampledData=(double*)calloc(numPoints, sizeof(double));
    if(!downsampledData) return;

    for(int i=0; i<numPoints;i++) 
    {
        downsampledData[i] = inputData[i * factor]; 
    }
	
    //aplicare fereastra RECTANGLE_
    WindowConst winConst;
    ScaledWindowEx(downsampledData, numPoints, RECTANGLE_, 0, &winConst);

    //calcul spectru de putere
    double *autoSpectrum=(double*)calloc(numPoints/2, sizeof(double));//pastram doar prima jumatate deoarece a doua reprezinta conjugata compleza(copia in oglinda) a primei jumatati

    double df = 0;//pasul în domeniul frecventa, rezolutia spectrala
    AutoPowerSpectrum(downsampledData, numPoints, 1.0 / fs_new, autoSpectrum, &df);//ofera puterea(V^2)

    double frequencyPeak, powerPeak;
    PowerFrequencyEstimate(autoSpectrum, numPoints / 2, -1.0, winConst, df, FREQ_SPAN, &frequencyPeak, &powerPeak);

    //convertim spectru pt afisare
    double *convertedSpectrum = (double *)calloc(numPoints / 2, sizeof(double));
    char unitString[32] = "V"; // unit de masura
    SpectrumUnitConversion(autoSpectrum, numPoints/ 2,0, SCALING_MODE_LINEAR, DISPLAY_UNIT_VRMS, df,winConst,convertedSpectrum, unitString);//transf in amplitudine (VRMS)

	double *freqAxis = calloc(numPoints/2, sizeof(double));
	for (int i = 0; i < numPoints/2; i++)//deoarece autospectrum contine numPoints/2 elemente
	{	
		freqAxis[i] = i * df;
	}

   	//plotez spectrul
	DeleteGraphPlot(panel,FREQ_PANEL_GRAPH_SPECTRUM,-1, VAL_DELAYED_DRAW);
    PlotXY(panel, FREQ_PANEL_GRAPH_SPECTRUM, freqAxis,convertedSpectrum, numPoints / 2, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
	//SAU fara a fi nevoie sa mai fie calculat freqAxis explicit
	//PlotWaveform(panel, FREQ_PANEL_GRAPH_SPECTRUM, convertedSpectrum,numPoints/2, VAL_DOUBLE,1.0, 0.0, 0.0, df,VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID,df,VAL_RED);

	
	int peakIndex = (int)(frequencyPeak / df);
	double powerPeakConverted = convertedSpectrum[peakIndex];
    // plotez pct maxim
	PlotPoint(panel, FREQ_PANEL_GRAPH_SPECTRUM, frequencyPeak, powerPeakConverted, VAL_ASTERISK, VAL_BLUE);
	SetCtrlVal(panel, FREQ_PANEL_FREQ_PEAK, frequencyPeak);
    SetCtrlVal(panel, FREQ_PANEL_POWER_PEAK, powerPeak);
	
	
	//plotez semnalul original in domeniul timp
	DeleteGraphPlot(panel, FREQ_PANEL_GRAPH_SIGNAL, -1, VAL_DELAYED_DRAW);
	PlotY(panel, FREQ_PANEL_GRAPH_SIGNAL, inputData, numPoints*factor, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);
	

    free(autoSpectrum);
    free(convertedSpectrum);
	free(freqAxis);
	free(downsampledData);
	
	
	
	
	
	
	
	
	
	//SPECTRU DUPA FILTRARE
	int windowType, filterType;
    GetCtrlVal(panel, FREQ_PANEL_WINDOW_S, &windowType);
    GetCtrlVal(panel, FREQ_PANEL_FILTER_S, &filterType);
	
	int numPointsNedded=numPoints*factor;
	double *processedData = (double*)calloc(numPointsNedded, sizeof(double));
    if (!processedData) return;

    // copiem semnalul original în bufferul de procesare
    memcpy(processedData, inputData, numPointsNedded * sizeof(double));

	int status;
	double lowerCutoffFreq=fs_new/6;//1/3 din spectrul de dupa downsampling * 1/2=1/6(Nyquist), cu factor de 8 lowerCutoffFreq=918.5
	double upperCutoffFreq=fs_new/3;//2/3 din spectrul de dupa downsampling *1/2=1/3, cu factor de 8 lowerCutoffFreq=1837.5
    // aplicam filtrul pe semnal
    switch (filterType)
    {
        case 0:  // Chebyshev I
		{
			status = Ch_BPF(processedData, numPointsNedded, sampleRate, lowerCutoffFreq, upperCutoffFreq, RIPPLE_DB, FILTER_ORDER, processedData);//processedData este si input si output, este permis in help
			if (status != 0) 
			{
        		MessagePopup("eroare", "eroare la aplicarea filtrului trece banda Chebyshev I");
			}
    
            break;
		}
        case 1:  // Chebyshev II
		{
			status = InvCh_BPF(processedData, numPointsNedded, sampleRate, lowerCutoffFreq, upperCutoffFreq, STOP_BAND_ATTEN_DB, FILTER_ORDER, processedData);//processedData este si input si output, este permis in help
			if (status != 0) 
			{
        		MessagePopup("eroare", "eroare la aplicarea filtrului trece banda Chebyshev II");
			}
            break;
		}
		default:
			break;
    }
	
    
    double *downsampledData2=(double*)calloc(numPoints, sizeof(double));
    if(!downsampledData2) return;

    for(int i=0; i<numPoints;i++) 
    {
        downsampledData2[i] = processedData[i * factor]; 
    }
	
    //aplicare fereastra corespunzatoare
	WindowConst winConst2;
	 switch (windowType)
    {
        case 0:  // Blackman
            ScaledWindowEx(downsampledData2, numPoints, BLKMAN, 0, &winConst2);
            break;
        case 1:  // Triangular
            ScaledWindowEx(downsampledData2, numPoints, TRIANGLE, 0, &winConst2);
            break;
        default:  
            break;
    }

    //calcul spectru de putere
    double *autoSpectrum2=(double*)calloc(numPoints/2, sizeof(double));
    double df2 = 0;//pasul în domeniul frecventa
    AutoPowerSpectrum(downsampledData2, numPoints, 1.0 / fs_new, autoSpectrum2, &df2);//1/numpoints

    //convertim spectru pt afisare
    double *convertedSpectrum2 = (double *)calloc(numPoints / 2, sizeof(double));
    char unitString2[32] = "V"; // unit de masura
    SpectrumUnitConversion(autoSpectrum2, numPoints/2,0, SCALING_MODE_LINEAR, DISPLAY_UNIT_VRMS, df2,winConst2,convertedSpectrum2, unitString2);

	double *freqAxis2 = calloc(numPoints/2, sizeof(double));
	for (int i = 0; i < numPoints/2; i++)
	{	
		freqAxis2[i] = i * df2;
	}

   //plotez spectru filtrat
	DeleteGraphPlot(panel,FREQ_PANEL_GRAPH_SPECTRUM_FILTER,-1, VAL_DELAYED_DRAW);
    PlotXY(panel, FREQ_PANEL_GRAPH_SPECTRUM_FILTER, freqAxis2,convertedSpectrum2, numPoints / 2, VAL_DOUBLE, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_RED);
	
	
	//plotez semnalul filtrat in domeniul timp
	DeleteGraphPlot(panel, FREQ_PANEL_GRAPH_SIGNAL_FILTER, -1, VAL_DELAYED_DRAW);
    PlotY(panel, FREQ_PANEL_GRAPH_SIGNAL_FILTER, processedData, numPointsNedded, VAL_DOUBLE, VAL_THIN_LINE, VAL_EMPTY_SQUARE, VAL_SOLID, VAL_CONNECTED_POINTS, VAL_BLUE);

	free(processedData);
    free(autoSpectrum2);
    free(convertedSpectrum2);
	free(freqAxis2);
	free(downsampledData2);
	
}

void GetCurrentDateAndTime(char *timeStr)
{
    double currentTimeInSeconds;
    GetCurrentDateTime(&currentTimeInSeconds);//intoarce nr de secunde incepand de la 1 ianuarie 1990

    //formatul pentru data si ora
    const char *formatString = "%Y-%m-%d_%H-%M-%S";  //YYYY-MM-DD_HH-MM-SS
    
    //calculam dimensiune buffer
    int bufferSize = FormatDateTimeString(currentTimeInSeconds, formatString, NULL, 0);
    
    if (bufferSize < 0) {
        MessagePopup("Eroare", "Nu s-a putut formata timpul.");
        return;
    }
    //alocam memoria 
    char *dateTimeBuffer = malloc(bufferSize + 1);  //+1 pentru caracterul'\0'
    
    if (dateTimeBuffer == NULL) {
        MessagePopup("Eroare", "Nu s-a putut aloca memorie pt buffer");
        return;
    }
    //formatarea timpului curent în buffer
    FormatDateTimeString(currentTimeInSeconds, formatString, dateTimeBuffer, bufferSize + 1);
    
    //copiem rezultatul în timeStr
    strcpy(timeStr, dateTimeBuffer);
    
    //eliberam memoria 
    free(dateTimeBuffer);
}

int CVICALLBACK OnTimer (int panel, int control, int event,
						 void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_TIMER_TICK:
		{
			
			/*int start = fftIndex * numberPointsFFT;
			if (start + numberPointsFFT > displayPoints)
			{
				//MessagePopup("gata","gata");
			    fftIndex = 0;
			    start = 0;
			}*/
			
			int pointsNeeded = numberPointsFFT * factor; 
			int start = fftIndex * pointsNeeded; 

			if (start + pointsNeeded > displayPoints)
			{
				MessagePopup("gata","Depasire limita nr de esantioane referitoare primelor 6 secunde");
			    fftIndex = 0;
			    start = 0;
			}
			//sample_rate=44100 esant/s, 6*44100=264600, number_max_points_FFT*factor=264600, alegem factor=8 deci
			//number_max_points_FFT=33075, dar dorim ca number_max_points_FFT=dimensiunea ferestrei de timp pt FFT sa fie putere a lui doi, asa ca
			//vom alege o fereastra de dimensiune maxima=32768=2^15
			
			SetCtrlVal(panel,FREQ_PANEL_INDEX,fftIndex);
			CalculateSpectrum(panel, &waveData[start], numberPointsFFT);
			fftIndex++;
			
            int bitmapID;
            char fileName[256];
			char time[256];//stocheaza data si ora curenta
			GetCurrentDateAndTime(time);
			
            GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_SPECTRUM , 1, &bitmapID);
            sprintf(fileName, "C:\\Users\\Alina\\facultate\\apd_p\\capturi_spectru\\spectrum%d___%s.jpg", fftIndex,time);
            SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
            DiscardBitmap(bitmapID);
			
            GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_SPECTRUM_FILTER , 1, &bitmapID);
            sprintf(fileName, "C:\\Users\\Alina\\facultate\\apd_p\\capturi_spectru\\spectrumFiltered%d___%s.jpg", fftIndex,time);
            SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
            DiscardBitmap(bitmapID);
			
			GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_SIGNAL , 1, &bitmapID);
            sprintf(fileName, "C:\\Users\\Alina\\facultate\\apd_p\\capturi_spectru\\signalRaw%d___%s.jpg", fftIndex,time);
            SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
            DiscardBitmap(bitmapID);
			
			GetCtrlDisplayBitmap(panel, FREQ_PANEL_GRAPH_SIGNAL_FILTER , 1, &bitmapID);
            sprintf(fileName, "C:\\Users\\Alina\\facultate\\apd_p\\capturi_spectru\\signalFiltered%d___%s.jpg", fftIndex,time);
            SaveBitmapToJPEGFile(bitmapID, fileName, JPEG_PROGRESSIVE, 100);
            DiscardBitmap(bitmapID);
		

			break;
		}
	}
	return 0;
}


int CVICALLBACK OnDimWindow2 (int panel, int control, int event,
							  void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int val;
			GetCtrlVal(panel,FREQ_PANEL_DIMENSIUNE_F2,&val);
			numberPointsFFT=val;

			break;
	}
	return 0;
}

int CVICALLBACK OnStopDebuggingTimer (int panel, int control, int event,
									  void *callbackData, int eventData1, int eventData2)
{
	switch (event)
	{
		case EVENT_COMMIT:
			int val;
			GetCtrlVal(panel,FREQ_PANEL_START_STOP_TIMER,&val);
			if(val==1)
				SetCtrlAttribute(panel,FREQ_PANEL_TIMER,ATTR_ENABLED,0);
			else if(val==0)
				SetCtrlAttribute(panel,FREQ_PANEL_TIMER,ATTR_ENABLED,1);

			break;
	}
	return 0;
}

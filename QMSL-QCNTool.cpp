#include <CLI11.hpp>
#include "QCLoader.h"
#include <iostream>
#include <String>
#include <chrono>
#include <codecvt>
#include <locale>
#include <ctime>
#include <iomanip>
#include <fstream>

using namespace std;

void SetLibraryMode()
{
    std::cout << "\nSetting QPST mode...";
    QLIB_SetLibraryMode(0);
    std::cout << " OK";
}

bool ConnectPort(DiagInfo &info)
{
    std::cout << "\nConnecting to phone...";
    info.hndl = QLIB_ConnectServer(info.portnum);
    unsigned int a = QLIB_IsPhoneConnected(info.hndl);
    if (a)
    {
        std::cout << " OK";
        unsigned long _iMSM_HW_Version = 0;
        unsigned long _iMobModel = 0;
        char _sMobSwRev[512];
        char _sModelStr[512];
        unsigned char bOk;
        bOk = QLIB_DIAG_EXT_BUILD_ID_F(info.hndl, &_iMSM_HW_Version, &_iMobModel, _sMobSwRev, _sModelStr);
        if (bOk)
        {
            std::cout << "\nMSM-HW ver : ";
            std::cout << std::to_string(_iMSM_HW_Version) << std::endl;
            std::cout << "\nMobModel : ";
            std::cout << std::to_string(_iMobModel) << std::endl;
            std::cout << "\nSoftware : ";
            std::cout << _sMobSwRev << std::endl;
        }
        return true;
    }
    else
    {
        std::cout << " error";
        std::cout << "\nPlease select a valid diag port!";
        return false;
    }
}
bool SetSIMDual(DiagInfo &info, bool dual)
{
    std::cout << "\nSet Multi Sim...";
    if (dual)
    {
        unsigned char res = QLIB_NV_SetTargetSupportMultiSIM(info.hndl, true);
        if (res)
        {
            std::cout << " 2";
            return true;
        }
        else
        {
            std::cout << " error";
            return false;
        }
    }
    else
    {
        if (QLIB_NV_SetTargetSupportMultiSIM(info.hndl, false))
        {
            std::cout << " 1";
            return true;
        }
        else
        {
            std::cout << " error";
            return false;
        }
    }
}

bool SyncEFS(DiagInfo &info)
{
    std::cout << "\nSyncing EFS...";
    unsigned char b = 0;
    unsigned char b2 = 0;
    b = 47;
    b2 = 4;
    try
    {
        QLIB_EFS2_SyncWithWait(info.hndl, &b, 2000, &b2);
    }
    catch (...)
    {
        std::cout << " error";
        std::cout << "\nCan not sync EFS";
        return false;
    }
    std::cout << " OK";
    return true;
}

bool RebootNormal(DiagInfo &info)
{
    std::cout << "Rebooting phone...";
    QLIB_DIAG_CONTROL_F(info.hndl, MODE_OFFLINE_D_F);
    Sleep(2000);
    QLIB_DIAG_CONTROL_F(info.hndl, MODE_RESET_F);
    std::cout << " OK";
    return true;
}

typedef struct
{
    std::wstring imei;
    std::wstring tac;
    std::wstring fac;
    std::wstring snr;
    std::wstring svn;
    std::wstring luhnCode;
} Imei_Info;

string ReadIMEI(DiagInfo &info, int index)
{
    unsigned char array[128];
    std::wstring array2[15];
    int array3[15];
    unsigned short num1 = 4;
    unsigned char res = QLIB_DIAG_NV_READ_EXT_F(info.hndl, NV_UE_IMEI_I, array, index, 128, &num1);
    if (!res)
        return "000000000000000";
    int num = 0;
    for (int i = 1; i <= 8; i++)
    {
        if (i != 8)
        {
            array3[num] = static_cast<int>(array[i]);
            array3[num] &= 240;
            array3[num] >>= 4;
            array3[num + 1] = static_cast<int>(array[i + 1] & 15);
        }
        else
        {
            array3[num] = static_cast<int>(array[i]);
            array3[num] &= 240;
            array3[num] >>= 4;
        }
        num += 2;
    }
    Imei_Info imeiinfo;
    for (int j = 0; j < 15; j++)
    {
        array2[j] = std::to_wstring(array3[j]);
        if (j < 6)
        {
            imeiinfo.tac += array2[j];
        }
        else if (j >= 6 && j <= 7)
        {
            imeiinfo.fac += array2[j];
        }
        else if (j >= 7 && j <= 13)
        {
            imeiinfo.snr += array2[j];
        }
    }
    imeiinfo.luhnCode = array2[14];
    imeiinfo.imei = imeiinfo.tac + imeiinfo.fac + imeiinfo.snr + imeiinfo.luhnCode;
    if (imeiinfo.imei.size() != 15)
    {
        return "000000000000000";
    }
    std::wstring_convert<std::codecvt_utf8<wchar_t>> myconv;
    std::string utf8_imei = myconv.to_bytes(imeiinfo.imei);
    return utf8_imei;
}

bool SendSPC(DiagInfo &info, const std::string &SPC)
{
    std::cout << "\nSending SPC...";
    unsigned char piSPC_Result;
    // 将SPC复制到unsigned char数组
    unsigned char test2[6];
    std::memcpy(test2, SPC.c_str(), SPC.size());
    if (QLIB_DIAG_SPC_F(info.hndl, test2, &piSPC_Result))
    {
        std::cout << " OK";
        // 假设ReadIMEI返回std::string类型
        std::string IMEI1 = ReadIMEI(info, 0);
        std::string IMEI2 = ReadIMEI(info, 1);
        std::cout << "\nPhone IMEI1 : ";
        std::cout << IMEI1;
        std::cout << "\nPhone IMEI2 : ";
        std::cout << IMEI2;
        return true;
    }
    else
    {
        std::cout << " error";
    }
    return false;
}

bool ConnectDevice(DiagInfo &info)
{
    SetLibraryMode();
    if (!ConnectPort(info))
    {
        return false;
    }
    if (!SendSPC(info, "000000"))
    {
        return false;
    }

    if (!SetSIMDual(info, !(ReadIMEI(info, 0) == ReadIMEI(info, 1))))
    {
        return false;
    }
    return true;
}

std::string createFilePath(const std::string &current_path)
{
    if (current_path.empty())
    {
        return "";
    }

    time_t time_seconds = time(0);
    struct tm now_time;
    localtime_s(&now_time, &time_seconds);
    std::ostringstream timestamp;
    timestamp << std::put_time(&now_time, "%Y%m%d%H%M%S");
    std::string file_path = current_path + "/" + "QCN_" + timestamp.str() + ".qcn";
    std::replace(file_path.begin(), file_path.end(), ':', '_');
    std::replace(file_path.begin(), file_path.end(), ' ', '_');
    return file_path;
}

void MonitorNetwork(DiagInfo &info)
{
    std::cout << "\nCollecting Network Parameters...\n";

    // 1. Operating Mode
    unsigned long phoneMode = 0;
    if (QLIB_GetPhoneOperatingMode(info.hndl, &phoneMode))
    {
        std::cout << "Operating Mode: " << phoneMode;
        switch (phoneMode)
        {
            case 0: std::cout << " (Power Off)"; break;
            case 1: std::cout << " (FTM)"; break;
            case 2: std::cout << " (Offline)"; break;
            case 3: std::cout << " (Offline Analog)"; break;
            case 4: std::cout << " (Offline CDMA)"; break;
            case 5: std::cout << " (Online)"; break;
            case 6: std::cout << " (LPM)"; break;
            case 7: std::cout << " (Reset)"; break;
            case 8: std::cout << " (Net Test GW)"; break;
            default: std::cout << " (Unknown)"; break;
        }
        std::cout << std::endl;
    }
    else
    {
        std::cout << "Failed to get Operating Mode." << std::endl;
    }

    // 2. Call State and System Mode
    unsigned long callState = 0;
    unsigned long systemMode = 0;
    if (QLIB_GetPhoneCallState_V2(info.hndl, &callState, &systemMode))
    {
        std::cout << "Call State: " << callState << std::endl;
        std::cout << "System Mode: " << systemMode;
        switch (systemMode)
        {
            case 0: std::cout << " (No Service)"; break;
            case 1: std::cout << " (AMPS)"; break;
            case 2: std::cout << " (CDMA)"; break;
            case 3: std::cout << " (GSM)"; break;
            case 4: std::cout << " (HDR)"; break;
            case 5: std::cout << " (WCDMA)"; break;
            case 6: std::cout << " (GPS)"; break;
            case 7: std::cout << " (GW)"; break;
            case 8: std::cout << " (WLAN)"; break;
            case 9: std::cout << " (LTE)"; break;
            case 10: std::cout << " (GWL)"; break;
            default: std::cout << " (Unknown)"; break;
        }
        std::cout << std::endl;
    }
    else
    {
        std::cout << "Failed to get Call State/System Mode." << std::endl;
    }

    // 3. Rx Level (Try FTM commands - might work in Online for some targets/modes)
    // Try GSM RSSI
    unsigned long rssi = 0;
    if (QLIB_FTM_GET_RSSI(info.hndl, &rssi))
    {
         std::cout << "GSM RSSI: " << rssi << std::endl;
    }

    // Try Rx Level dBm
    short rxAGC = 0;
    short rxPowerdBm = 0;
    unsigned short ftmError = 0;
    if (QLIB_FTM_GET_RX_LEVEL_DBM(info.hndl, &rxAGC, &rxPowerdBm, &ftmError))
    {
        if (ftmError == 0)
        {
             std::cout << "Rx AGC: " << rxAGC << std::endl;
             std::cout << "Rx Power (dBm/10): " << rxPowerdBm << " (" << (rxPowerdBm/10.0) << " dBm)" << std::endl;
        }
    }

    // 4. Legacy Status (CDMA/Analog mainly, but might give channel)
    unsigned long ESN = 0;
    unsigned short RF_mode = 0;
    unsigned long MIN1_Analog = 0;
    unsigned long MIN1_CDMA = 0;
    unsigned short MIN2_Analog = 0;
    unsigned short MIN2_CDMA = 0;
    unsigned short CDMA_RX_State = 0;
    unsigned char CDMA_Good_Frames = 0;
    unsigned short Analog_Bad_Frames = 0;
    unsigned short Analog_Word_Syncs = 0;
    unsigned short Entry_Reason = 0;
    unsigned short Current_Chan = 0;
    unsigned char CDMA_Code_Chan = 0;
    unsigned short Pilot_Base = 0;
    unsigned short SID = 0;
    unsigned short NID = 0;
    unsigned short LocaID = 0;
    unsigned short RSSI = 0;
    unsigned char Power = 0;

    if (QLIB_DIAG_STATUS_REQUEST_F(info.hndl, &ESN, &RF_mode, &MIN1_Analog, &MIN1_CDMA, &MIN2_Analog, &MIN2_CDMA, &CDMA_RX_State,
        &CDMA_Good_Frames, &Analog_Bad_Frames, &Analog_Word_Syncs, &Entry_Reason, &Current_Chan, &CDMA_Code_Chan,
        &Pilot_Base, &SID, &NID, &LocaID, &RSSI, &Power))
    {
        std::cout << "Legacy Status:" << std::endl;
        std::cout << "  RF Mode: " << RF_mode << std::endl;
        std::cout << "  Channel: " << Current_Chan << std::endl;
        std::cout << "  SID: " << SID << std::endl;
        std::cout << "  NID: " << NID << std::endl;
    }
}

int main(int argc, char **argv)
{
    CLI::App app{"QCNTool"};
    app.set_version_flag("--version", "1.5.0", "A tool to download/flash qcn from/to your phone");
    app.set_help_flag("-h,--help", "a tool to download/flash qcn from/to your phone");
    bool writeqcn = false;
    bool readqcn = false;
    bool monitor = false;
    int targetport = 0;
    std::string targetpath;
    app.add_flag("--write, -w", writeqcn, "Write qcn to your phone");
    app.add_flag("--read, -r", readqcn, "Backup qcn from your phone");
    app.add_flag("--monitor, -m", monitor, "Monitor Network Parameters (Mode, Band, RSSI)");
    app.add_option("--port, -p", targetport, "Set 901D port number")->required();
    app.add_option("--file, -f", targetpath, "QCN file path");
    CLI11_PARSE(app, argc, argv);
    // 创建DiagInfo实例并赋值
    DiagInfo info;
    info.portnum = targetport;
    if ((writeqcn && readqcn) || (monitor && (writeqcn || readqcn)))
    {
        std::cout << "Invalid function quest. Please select only one action.";
        return 1;
    }
    std::cout << "a small free tool to flash/backup qcn into/from your phone\n";
    if (!ConnectDevice(info))
    {
        QLIB_DisconnectServer(info.hndl);
        return 1;
    }

    if (monitor)
    {
        MonitorNetwork(info);
    }
    else if (writeqcn)
    {
        if (targetpath == "")
        {
            std::cout << "please input file path";
            QLIB_DisconnectServer(info.hndl);
            return 1;
        }
        std::cout << "\nLoading Data File...";
        int get1 = -1;
        int get2 = -1;
        if (!QLIB_NV_LoadNVsFromQCN(info.hndl, targetpath.c_str(), &get1, &get2))
        {
            std::cout << " error";
            QLIB_DisconnectServer(info.hndl);
            return 1;
        }
        else
        {
            std::cout << " OK";
            std::cout << "\nWriting Data File to phone...";
            int res2;
            if (!QLIB_NV_WriteNVsToMobile(info.hndl, &res2))
            {
                std::cout << " error";
                QLIB_DisconnectServer(info.hndl);
                return 1;
            }
            else
            {
                std::cout << " OK";
            }
        }
    }
    else if (readqcn)
    {
        if (targetpath.empty())
        {
            targetpath = createFilePath(argv[0]);
        }
        else
        {
            std::cerr << "file path should be null" << std::endl;
            return 1;
        }
        int renas2;
        char *inputpath = const_cast<char *>(targetpath.c_str());
        std::cout << "\nReading QCN from phone...";
        if (!QLIB_BackupNVFromMobileToQCN(info.hndl, inputpath, &renas2))
        {
            std::cout << " error";
            QLIB_DisconnectServer(info.hndl);
            return 1;
        }
        else
        {
            std::cout << " OK";
            std::cout << "\nBackup file : ";
            std::cout << targetpath;
            std::cout << "\n";
        }
    }
    QLIB_DisconnectServer(info.hndl);
    return 0;
}
/*
 * Copyright (C) 2012 The CyanogenMod Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.android.internal.telephony;

import static com.android.internal.telephony.RILConstants.*;

import android.content.Context;
import android.os.AsyncResult;
import android.os.Message;
import android.os.Parcel;
import android.os.SystemProperties;
import android.telephony.Rlog;
import android.telephony.PhoneNumberUtils;
import android.telephony.ModemActivityInfo;

import com.android.internal.telephony.uicc.SpnOverride;
import com.android.internal.telephony.RILConstants;

import java.io.IOException;

import java.lang.Runtime;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;

/**
 * Custom RIL to handle unique behavior of SPRD RIL
 *
 * {@hide}
 */
public class SamsungSPRDRIL extends RIL implements CommandsInterface {

    public static final int RIL_UNSOL_DEVICE_READY_NOTI = 11008;
    public static final int RIL_UNSOL_AM = 11010;
    public static final int RIL_UNSOL_SIM_PB_READY = 11021;

    protected static final byte[] RAW_HOOK_OEM_CMD_SWITCH_DATAPREFER;

    static {
        RAW_HOOK_OEM_CMD_SWITCH_DATAPREFER = new byte[] { 0x09, 0x04 };
    }

    public SamsungSPRDRIL(Context context, int preferredNetworkType, int cdmaSubscription) {
        this(context, preferredNetworkType, cdmaSubscription, null);
    }

    private int mLastPreferredNetworkType = -1;
    private long mLastPowerOnMs = 0;

    public SamsungSPRDRIL(Context context, int preferredNetworkType,
            int cdmaSubscription, Integer instanceId) {
        super(context, preferredNetworkType, cdmaSubscription, instanceId);
        // Modem bootup sequence already sets slot 0 = WCDMA/GSM (0) and slot 1 = GSM only (1).
        mLastPreferredNetworkType = (instanceId != null && instanceId == 1) ? 1 : 0;
    }

    @Override
    public void setPreferredNetworkType(int networkType, Message response) {
        boolean isSlot2 = (mInstanceId != null && mInstanceId == 1);
        if (isSlot2 || networkType == mLastPreferredNetworkType) {
            if (RILJ_LOGD) riljLog("setPreferredNetworkType(" + networkType +
                    ") suppressed (slot2=" + isSlot2 + ", current=" + mLastPreferredNetworkType + ")");
            if (response != null) {
                AsyncResult.forMessage(response, null, null);
                response.sendToTarget();
            }
            return;
        }
        mLastPreferredNetworkType = networkType;
        super.setPreferredNetworkType(networkType, response);
    }

    @Override
    public void setRadioPower(boolean on, Message result) {
        synchronized (this) {
            long now = android.os.SystemClock.elapsedRealtime();
            if (on && (mLastPowerOnMs != 0 && (now - mLastPowerOnMs) < 10000)) {
                if (RILJ_LOGD) riljLog("setRadioPower(true) duplicate suppressed");
                if (result != null) {
                    AsyncResult.forMessage(result, null, null);
                    result.sendToTarget();
                }
                return;
            }
            mLastPowerOnMs = on ? now : 0;
        }
        super.setRadioPower(on, result);
    }

    @Override
    public void setGsmBroadcastConfig(
            com.android.internal.telephony.gsm.SmsBroadcastConfigInfo[] config, Message response) {
        if (RILJ_LOGD) riljLog("setGsmBroadcastConfig suppressed (prevents SC7727SE AT+CSCB 50s hang)");
        if (response != null) {
            AsyncResult.forMessage(response, null, null);
            response.sendToTarget();
        }
    }

    @Override
    public void setGsmBroadcastActivation(boolean activate, Message response) {
        if (RILJ_LOGD) riljLog("setGsmBroadcastActivation suppressed");
        if (response != null) {
            AsyncResult.forMessage(response, null, null);
            response.sendToTarget();
        }
    }

    @Override
    public void
    dial(String address, int clirMode, UUSInfo uusInfo, Message result) {
        RILRequest rr = RILRequest.obtain(RIL_REQUEST_DIAL, result);

        rr.mParcel.writeString(address);
        rr.mParcel.writeInt(clirMode);
        rr.mParcel.writeInt(0);     // CallDetails.call_type
        rr.mParcel.writeInt(1);     // CallDetails.call_domain
        rr.mParcel.writeString(""); // CallDetails.getCsvFromExtras

        if (uusInfo == null) {
            rr.mParcel.writeInt(0); // UUS information is absent
        } else {
            rr.mParcel.writeInt(1); // UUS information is present
            rr.mParcel.writeInt(uusInfo.getType());
            rr.mParcel.writeInt(uusInfo.getDcs());
            rr.mParcel.writeByteArray(uusInfo.getUserData());
        }

        if (RILJ_LOGD) riljLog(rr.serialString() + "> " + requestToString(rr.mRequest));

        send(rr);
    }

    @Override
    public void setDataAllowed(boolean allowed, Message result) {
        if (RILJ_LOGD) riljLog("setDataAllowed: allowed:" + allowed + " msg:" + result);
        if (allowed) {
            invokeOemRilRequestRaw(RAW_HOOK_OEM_CMD_SWITCH_DATAPREFER, result);
        } else {
            if (result != null) {
                // Fake the response since we are doing nothing to disallow mobile data
                AsyncResult.forMessage(result, 0, null);
                result.sendToTarget();
            }
        }
    }

    @Override
    public void getRadioCapability(Message response) {
        String rafString = mContext.getResources().getString(
            com.android.internal.R.string.config_radio_access_family);
        if (RILJ_LOGD) riljLog("getRadioCapability: returning static radio capability [" + rafString + "]");
        if (response != null) {
            Object ret = makeStaticRadioCapability();
            AsyncResult.forMessage(response, ret, null);
            response.sendToTarget();
        }
    }

    @Override
    public void startLceService(int reportIntervalMs, boolean pullMode, Message response) {
        if (RILJ_LOGD) riljLog("Link Capacity Estimate (LCE) service is not supported");
        if (response != null) {
            AsyncResult.forMessage(response, null, new CommandException(
                    CommandException.Error.REQUEST_NOT_SUPPORTED));
            response.sendToTarget();
        }
    }

    @Override
    protected Object
    responseCallList(Parcel p) {
        int num;
        int voiceSettings;
        ArrayList<DriverCall> response;
        DriverCall dc;

        num = p.readInt();
        response = new ArrayList<DriverCall>(num);

        for (int i = 0 ; i < num ; i++) {
            dc = new DriverCall();

            dc.state = DriverCall.stateFromCLCC(p.readInt());
            dc.index = p.readInt() & 0xff;
            dc.TOA = p.readInt();
            dc.isMpty = (0 != p.readInt());
            dc.isMT = (0 != p.readInt());
            dc.als = p.readInt();
            voiceSettings = p.readInt();
            dc.isVoice = (0 != voiceSettings);
            // Stock SM-J106H libril.so writes Samsung CallDetails (call_type,
            // call_domain, extras CSV) directly between isVoice and isVoicePrivacy.
            int call_type = p.readInt();
            int call_domain = p.readInt();
            String extras = p.readString();
            dc.isVoicePrivacy = (0 != p.readInt());
            dc.number = p.readString();
            int np = p.readInt();
            dc.numberPresentation = DriverCall.presentationFromCLIP(np);
            dc.name = p.readString();
            dc.namePresentation = p.readInt();
            int uusInfoPresent = p.readInt();
            if (uusInfoPresent == 1) {
                dc.uusInfo = new UUSInfo();
                dc.uusInfo.setType(p.readInt());
                dc.uusInfo.setDcs(p.readInt());
                byte[] userData = p.createByteArray();
                dc.uusInfo.setUserData(userData);
            }

            // Make sure there's a leading + on addresses with a TOA of 145
            dc.number = PhoneNumberUtils.stringFromStringAndTOA(dc.number, dc.TOA);

            response.add(dc);

            if (dc.isVoicePrivacy) {
                mVoicePrivacyOnRegistrants.notifyRegistrants();
            } else {
                mVoicePrivacyOffRegistrants.notifyRegistrants();
            }
        }

        Collections.sort(response);

        if ((num == 0) && mTestingEmergencyCall.getAndSet(false)) {
            if (mEmergencyCallbackModeRegistrant != null) {
                mEmergencyCallbackModeRegistrant.notifyRegistrant();
            }
        }

        return response;
    }

    @Override
    protected Object responseFailCause(Parcel p) {
        int numInts = p.readInt();
        int response[] = new int[numInts];
        for (int i = 0 ; i < numInts ; i++)
            response[i] = p.readInt();
        LastCallFailCause failCause = new LastCallFailCause();
        failCause.causeCode = response[0];
        if (p.dataAvail() > 0)
            failCause.vendorCause = p.readString();
        return failCause;
    }

    @Override
    protected void processUnsolicited(Parcel p, int type) {
        int originalDataPosition = p.dataPosition();
        int response = p.readInt();
        Object ret;
        try {
            switch (response) {
            case RIL_UNSOL_DEVICE_READY_NOTI:
                ret = responseVoid(p);
                break;
            case RIL_UNSOL_AM:
                ret = responseString(p);
                break;
            case RIL_UNSOL_SIM_PB_READY:
                ret = responseVoid(p);
                break;
            default:
                p.setDataPosition(originalDataPosition);
                super.processUnsolicited(p, type);
                return;
            }
        } catch (Throwable tr) {
            Rlog.e(RILJ_LOG_TAG, "Exception processing unsol response: " + response +
                    "Exception:" + tr.toString());
            return;
        }
        switch (response) {
        case RIL_UNSOL_DEVICE_READY_NOTI:
            if (RILJ_LOGD) riljLog("[UNSL]< UNSOL_DEVICE_READY_NOTI");
            break;
        case RIL_UNSOL_AM: {
            String amString = (String) ret;
            if (RILJ_LOGD) riljLog("[UNSL]< UNSOL_AM '" + amString + "'");
            try {
                Runtime.getRuntime().exec("am " + amString);
            } catch (IOException e) {
                e.printStackTrace();
                Rlog.e(RILJ_LOG_TAG, "am " + amString + " could not be executed.");
            }
            break;
        }
        case RIL_UNSOL_SIM_PB_READY:
            if (RILJ_LOGD) riljLog("[UNSL]< UNSOL_SIM_PB_READY");
            break;
        }
    }
}

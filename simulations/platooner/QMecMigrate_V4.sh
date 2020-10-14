#!/usr/bin/python

from socket import AF_INET, socket, SOCK_STREAM
from threading import Thread
from subprocess import call
from subprocess import check_output
from collections import OrderedDict
import datetime
import time
import sys
import random
import math
import numpy as np, pandas as pd
import os
import os.path
import subprocess
import pickle

def get_Card(dblRatio):
	if dblRatio<= 0.5:
		A=[abs(a-1/(1+math.exp(-20*(dblRatio-0.25)))) for a in [k/20.0 for k in range(0,20)]]
		y=A.index(min(A))
	else:
		y=int(math.floor((round((dblRatio-0.5),3)*1000)/100)) + 20 
	
	if y>=25:
		y = 25
	return y

intStartAt = 2
if len(sys.argv) >1:
	intStartAt = int(sys.argv[1])

gamma = 0.8
alpha = 0.2

#SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.77','meHost2.virtualisationInfrastructure':'192.168.0.81','meHost3.virtualisationInfrastructure':'192.168.0.85'}
SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.53','meHost2.virtualisationInfrastructure':'192.168.0.57'}

COMPCAP = {'meHost1.virtualisationInfrastructure': 4,'meHost2.virtualisationInfrastructure':2} #in FLOPS

MIGCOST = {'meHost1.virtualisationInfrastructure': 0.010,'meHost2.virtualisationInfrastructure':0.010} #in seconds

Max_VM = len(SERVERS)

Max_Range = 25 #Action space
rvWindowIntent = 10
rvWindow = rvWindowIntent

visit_Lim = Max_Range*30;
epsilon_min = 0.0
epsilon = 1.0

T_Lim=0.005 #max average proc delay in Seconds
T_Tol = 0.05 #Max tolerable communication delay

d_lambda=5
d_tol=0.05*d_lambda
w_eps=-0.5
w_oga=-0.25
w_0=0.25

FNULL = open(os.devnull, 'w')
K_Count = 0


if os.path.isfile("QMecMigrate_V4_Policy"):
	fleNme = 'QMecMigrate_V4_Policy'
	fleIn = open(r''+fleNme+'', 'rb')
	df_QDF = pickle.load(fleIn)
	fleIn.close()
else:
	list_all = []
	for k in range(0,(5*5)): #Number of GammaN, GammaP coordinates [Bubble]
		lista = []
		for x in range(0,Max_Range): #Tolerable communication delay ratios [Card in Bubble]
			lista.append([np.zeros((5,5)),np.zeros((5,5))]) 
		list_all.append(lista)
	df_QDF = pd.DataFrame(data=list_all)


if os.path.isfile("MecQueueLog") or os.path.isfile("MecPlatoonLog") :
	call("./startLog.sh",shell=True)
	print('Rewriting history...')
	
LastSim = 0

T_ref=0
T_ref_b4 = 0

ComD=0
r_x = 0

T_Mig = 0.010 #migration time in seconds

while True:
	if K_Count%10 == 0:
		fleNme = 'QMecMigrate_V4_Policy'
		fleOut = open(r''+fleNme+'', 'wb')
		pickle.dump(df_QDF, fleOut)
		fleOut.close()

	K_Count += 1
	
	timeOutCounter=0
	strLastQ=""
	timeLastCheck=0
	while True:		
		currTime = 0
		try:
			strQ=check_output(['./getLastSim.sh']).strip()
			if len(strQ)>0:
				currTime=int(float(strQ))								
		except:			
			print('Error reading Timestamp')
		
		if timeLastCheck!=currTime:
			timeLastCheck=currTime
			timeOutCounter=0
		else:
			timeOutCounter+=1
			time.sleep(0.1)
		
		if (currTime-LastSim) < 0:
			LastSim=0
		
		if (currTime-LastSim) == 0:
			timeOutCounter+=1
			time.sleep(0.1)			
		elif (currTime-LastSim) >= rvWindowIntent:
			rvWindow=currTime-LastSim
			LastSim=currTime		
			break
		else:
			time.sleep(0.1)
			
		if timeOutCounter>100:
			print('LastSim =' + str(LastSim))
			exit()	
	
	mec_list=[]
	#Tavg_list=[]
	T_ref_list=[]
	
	
	strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
	for mecHost in check_output(['./getPlacementOptions.sh',str(LastSim),str(rvWindow*1)]).strip().split('\n'): #Carry out implicit moving average by extending lookback by several widows to accentuate differences in mecHost traffic+processing capabilities
		if (float(mecHost.split()[2]) + T_Mig) < T_Tol or (mecHost.split()[0]==strMecHostAddress):
			mec_list.append(mecHost.split()[0])
			#Tavg_list.append(float(mecHost.split()[1]))
			T_ref_list.append(float(mecHost.split()[2]))
			
	#SUN_DOWNERS = dict(zip(mec_list,Tavg_list))
	#SUN_DOWNERS = OrderedDict(sorted(SUN_DOWNERS.items(), key=lambda x: x[1]))
	
	SUN_UP = dict(zip(mec_list,T_ref_list))
	SUN_UP = OrderedDict(sorted(SUN_UP.items(), key=lambda x: x[1]))
		
	visit_Lim=len(SUN_UP)*30 #Limit randomness to available options
	
	sys.stdout.flush()
	
	strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
	if K_Count > 1:				
		T_avg=float(SUN_UP[strMecHostAddress])
		T_ref=int(math.floor((round((T_avg/T_Lim),3)*1000)/200)) #		
		
		if T_ref>=4:
			T_ref = 4
		
	print("LastSim: " + str(LastSim) + " d_lambda: " + str(d_lambda))
	Gammas=check_output(['./getGammas.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()
	
	GammaN = int(math.floor((round(float(Gammas[0]),3)*1000)/200))
	GammaP = int(math.floor((round(float(Gammas[1]),3)*1000)/200))
	
	if GammaN == 5: 
		GammaN=4
		
	if GammaP == 5: 
		GammaP=4
	
	PosRef=GammaN+((1000/200)*GammaP)  # Get Bubble
	
	if K_Count > intStartAt:
		#REWARD PROCESS
		nCount = float(df_QDF.loc[PosRef_b4][ComD_b4][1][T_ref_b4_b4][T_ref_b4])
		if nCount<30:  # Avoid unnecessary increase in visitation count
			R_eps=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[0])*w_eps
			R_oga=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[1])*w_oga
			R_0=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[2])*w_0
			
			R_net=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[3])		
			r_x=R_eps+R_oga+R_0+R_net
			
					
			df_QDF.loc[PosRef_b4][ComD_b4][1][T_ref_b4_b4][T_ref_b4] = (nCount+1.0)

			r_prime = r_x + gamma*(df_QDF.loc[PosRef][ComD][0][T_ref_b4][T_ref]) 

			#UPDATE the right card in the correct box
			df_QDF.loc[PosRef_b4][ComD_b4][0][T_ref_b4_b4][T_ref_b4]= round(((r_prime-df_QDF.loc[PosRef_b4][ComD_b4][0][T_ref_b4_b4][T_ref_b4])/(nCount+1.0))+((nCount/(nCount+1.0))*(df_QDF.loc[PosRef_b4][ComD_b4][0][T_ref_b4_b4][T_ref_b4] )),4)
		
		print("df_QDF.loc["+str(PosRef_b4)+"]["+str(ComD_b4)+"][1]["+str(T_ref_b4_b4)+"]["+str(T_ref_b4) +"] = " + str(df_QDF.loc[PosRef_b4][ComD_b4][1][T_ref_b4_b4][T_ref_b4]))
		print("{PosRef},ComD,T_ref_b4,T_ref = {" + str(PosRef) + "}," + str(ComD) + "," + str(T_ref_b4) + "," + str(T_ref))
	
	
	#PICK CARD
	Curr_CAP= COMPCAP[SERVERS.keys()[list(SERVERS.values()).index(strMecHostAddress)]]
	
	print("This is SUN_UP...") 
	print SUN_UP
	x_sum = 0
	strAll=""
	blnEnough=True
	realCount =0
	for x in SUN_UP:
		T_All = float(SUN_UP[x])
		if x!=strMecHostAddress:
			T_All = T_All+T_Mig
		
		alpha_this = int(round((T_All/T_Tol)/0.25,0)) # Time taken to migrate and wait for the completion of pending jobs on candidate MEC normalised by maximum tolerated delay				
		Candi_CAP=COMPCAP[SERVERS.keys()[list(SERVERS.values()).index(x)]]
		Beta_this=int(round(np.tanh(Curr_CAP/Candi_CAP)/0.25,0)) #Relative to current processing power					
		y= Beta_this*5+alpha_this #Base 5, quantization into 4 levels from 0 to 1 (steps of 0.25)
		
		if df_QDF.loc[PosRef][y][1][T_ref_b4][T_ref] < 10:
			blnEnough = False
		
		strNowThis= "{" + str(PosRef) + "}," + str(y) + "," + str(T_ref_b4) + "," + str(T_ref) + " # "
		if strAll.find(strNowThis) == -1:
			x_sum += df_QDF.loc[PosRef][y][1][T_ref_b4][T_ref]		
			strAll += strNowThis
			realCount+=1
			print("{" + str(PosRef) + "}," + str(y) + "," + str(T_ref_b4) + "," + str(T_ref) + " = " + str(df_QDF.loc[PosRef][y][1][T_ref_b4][T_ref]))
		else:
			print( "Card already counted : " + strNowThis )
		
	
	#if blnEnough:
	#	epsilon = 1-(x_sum/(realCount*10.0))
	#else:	
	epsilon = 1-(x_sum/(visit_Lim+0.0))

	if round(epsilon,1) <= 0.0:
		epsilon = epsilon_min #0.001

	print("K_Count :" + str(K_Count))
	print("epsilon @" + str(epsilon))
	
	eps_act = int(np.concatenate((np.ones(int(round((1-epsilon)*1000))),np.zeros(int(round(epsilon*1000)))),axis=0)[np.random.randint(1000, size=1)[0]])
	print("eps Val = "+str(eps_act))
	sys.stdout.flush()
	callAct = 0
	pickAct = 0
	
		
	if eps_act == 1:		
		if K_Count > 1:
			max_reward=-1000.00
			intIndex=0			
			for x in SUN_UP:
				T_All = float(SUN_UP[x])
				if x!=strMecHostAddress:
					T_All = T_All+T_Mig					
			
				if T_All < T_Tol:
					alpha_this = int(round((T_All/T_Tol)/0.25,0)) # Time taken to migrate and wait for the completion of pending jobs on candidate MEC normalised by maximum tolerated delay				
					Candi_CAP=COMPCAP[SERVERS.keys()[list(SERVERS.values()).index(x)]]
					Beta_this=int(round(np.tanh(Curr_CAP/Candi_CAP)/0.25,0)) #Relative to current processing power					
					y= Beta_this*5+alpha_this #Base 5, quantization into 4 levels from 0 to 1 (steps of 0.25)
					
					if df_QDF.loc[PosRef][y][0][T_ref_b4][T_ref] > max_reward:
						pickAct = intIndex
						max_reward = df_QDF.loc[PosRef][y][0][T_ref_b4][T_ref] 
						
				intIndex=intIndex+1			
			print("Acting GREEDILY pickAct = " + str(pickAct)) 
			#call("echo " + currTime + " " + str(GammaN) + " " + str(GammaP) + " " + str(T_ref) + " " + str(act_now[pickAct]) + " >> " + str(datetime.datetime.now().strftime ("%Y%m%d")) + "_MANOQ_PolMon",shell=True)
	else:
		x_act = np.zeros(len(SUN_UP)*2)
		
		#WEIGHTED FAIR EXPLORATION
		abs_sum = 0.0
		for x in SUN_UP:
			T_All = float(SUN_UP[x])
			if x!=strMecHostAddress:
				T_All = T_All+T_Mig
			if T_All < T_Tol:
				alpha_this = int(round((T_All/T_Tol)/0.25,0)) # Time taken to migrate and wait for the completion of pending jobs on candidate MEC normalised by maximum tolerated delay				
				Candi_CAP=COMPCAP[SERVERS.keys()[list(SERVERS.values()).index(x)]]
				Beta_this=int(round(np.tanh(Curr_CAP/Candi_CAP)/0.25,0)) #Relative to current processing power					
				y= Beta_this*5+alpha_this #Base 5, quantization into 4 levels from 0 to 1 (steps of 0.25)
				abs_sum += abs(df_QDF.loc[PosRef][y][0][T_ref_b4][T_ref])
			
		intIndex=0
		
		strChecker=""
		if x_sum  > 0:
			for x in SUN_UP:
				T_All = float(SUN_UP[x])
				if x!=strMecHostAddress:
					T_All = T_All+T_Mig
				if T_All < T_Tol:
					alpha_this = int(round((T_All/T_Tol)/0.25,0)) # Time taken to migrate and wait for the completion of pending jobs on candidate MEC normalised by maximum tolerated delay				
					Candi_CAP=COMPCAP[SERVERS.keys()[list(SERVERS.values()).index(x)]]
					Beta_this=int(round(np.tanh(Curr_CAP/Candi_CAP)/0.25,0)) #Relative to current processing power					
					y= Beta_this*5+alpha_this #Base 5, quantization into 4 levels from 0 to 1 (steps of 0.25)					
					
					visitCount=df_QDF.loc[PosRef][y][1][T_ref_b4][T_ref]
					
					x_act[intIndex] = ((x_sum-visitCount)/x_sum) *((df_QDF.loc[PosRef][y][0][T_ref_b4][T_ref])+abs_sum) #(1-np.tanh((visitCount/x_sum)))*						
					strChecker+=str(x_act[intIndex] ) + " "
				intIndex=intIndex+1
			print("x_act = "+strChecker)
		if sum(x_act) > 0:
			arr_Consider = np.concatenate([np.ones(int(round((x/sum(x_act)),3)*1000))*(i-1) for i,x in enumerate(x_act,1)])
		else:
			arr_Consider = range(0,(len(x_act)/2))
		#arr_Consider = range(0,len(x_act))
		
		pickAct = int(arr_Consider[np.random.randint(len(arr_Consider), size=1)[0]])
		print("Acting RANDOMLY pickAct = " + str(pickAct)) 
	
	Elegi_MEC_Address=[k for i,k in enumerate(SUN_UP,1)][pickAct]
	
	T_All = float(SUN_UP[Elegi_MEC_Address])
	if Elegi_MEC_Address!=strMecHostAddress:
		T_All = T_All+T_Mig
	if T_All < T_Tol:
		alpha_this = int(round((T_All/T_Tol)/0.25,0)) # Time taken to migrate and wait for the completion of pending jobs on candidate MEC normalised by maximum tolerated delay				
		Candi_CAP=COMPCAP[SERVERS.keys()[list(SERVERS.values()).index(Elegi_MEC_Address)]]
		Beta_this=int(round(np.tanh(Curr_CAP/Candi_CAP)/0.25,0)) #Relative to current processing power					
		ComD= Beta_this*5+alpha_this #Base 5, quantization into 4 levels from 0 to 1 (steps of 0.25)			
	
		
	Elegi_MEC_Host=SERVERS.keys()[list(SERVERS.values()).index(Elegi_MEC_Address)]
	
	print("Current MEC Host =" + strMecHostAddress +", Elected MEC Host = " + str(Elegi_MEC_Address) +"\n")
	
	#Commit Change to OMNET Simulation
	call("echo " + Elegi_MEC_Host + " > quo_MecHost.tmp; ./writeBack.sh ",shell=True)
	
	if strMecHostAddress != Elegi_MEC_Address:		
		call("echo " + str(currTime) + " " + Elegi_MEC_Host + " " +  str(PosRef) + " " + str(ComD)  + " " + str(T_ref_b4)  + " " + str(T_ref)  + " " + str(eps_act) + " " + str(epsilon) + " >> MovedMecHosts",shell=True)

	#print(strDamper+"callAct = " + str(callAct))
	sys.stdout.flush()

	#Save priors, form coordinates of Q(S,A)
	T_ref_b4_b4 = T_ref_b4 
	T_ref_b4 = T_ref
	
	ComD_b4 = ComD	
	PosRef_b4=PosRef
	
	sys.stdout.flush()
	time.sleep(0.5)

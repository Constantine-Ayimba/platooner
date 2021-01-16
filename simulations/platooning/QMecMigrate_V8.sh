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

#SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.192.168.0.157','meHost2.virtualisationInfrastructure':'192.168.0.81','meHost3.virtualisationInfrastructure':'192.168.0.161'}
SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.181','meHost2.virtualisationInfrastructure':'192.168.0.185','meHost3.virtualisationInfrastructure':'192.168.0.189','meHost4.virtualisationInfrastructure':'192.168.0.193','meHost5.virtualisationInfrastructure':'192.168.0.197','meHost6.virtualisationInfrastructure':'192.168.0.201'}

E_LIST= {'192.168.0.181':'eNodeB1','192.168.0.185':'eNodeB2','192.168.0.189':'eNodeB3','192.168.0.193':'eNodeB4','192.168.0.197':'eNodeB5','192.168.0.201':'eNodeB6'}

Max_VM = len(SERVERS)

Max_Range = 25 # Part state space, rows of Q-Table
rvWindowIntent = 20
rvWindow = rvWindowIntent

visit_Lim = Max_Range*20;
epsilon_min = 0.01
epsilon = 1.0

T_Lim=0.01 #max average proc delay in Seconds
T_Tol = 0.05 #Max tolerable communication delay

strPreviousMEC=""

def get_AlphaBeta(strAddress,MigTime):
	global T_All	
	global T_Tol
	global SUN_UP	
	global SERVERS	
	global LastSim
	global strMecHostAddress
	global rvWindow
	global blnSameHost
	global SwitchCardPos
	
	SwitchCardPos = int(MEC_CAP[strAddress][1])+1 
	
		
	T_All = float(SUN_UP[strAddress])+MigTime
	if T_All >= T_Tol:
		y = -1
	else:		
		alpha_this = int(round((T_All/T_Tol)/0.25,0)) # Time taken to migrate and wait for the completion of pending jobs on candidate MEC normalised by maximum tolerated delay
				
		PerfRatio = float(MEC_CAP[strAddress][0]) #float(check_output(['./getHostCap.sh',str(LastSim),str(rvWindow),strAddress,strMecHostAddress])) #Relative to current processing power	
		
		if PerfRatio<0:
			return -1
		
		Beta_this=int(math.floor(PerfRatio/0.25)) 				
		y = Beta_this*5+alpha_this #Base 5, quantization into 4 levels from 0 to 1 (steps of 0.25)
		
	return y				

def get_Tcc(strAddress):	
	global SUN_UP
	global SUN_RISE
	global T_Lim
	global strPreviousMEC
	
	T_MigRou=0.0
	if strAddress==strMecHostAddress:
		T_MigArr=check_output(['./getRouTime.sh',str(LastSim),str(rvWindow),E_LIST[strAddress],str(N_Cars*1)]).strip().split()
		T_MigRou = float(T_MigArr[0])+float(T_MigArr[1])
	
	T_avg=float(SUN_UP[strAddress]) #+T_MigRou
	y=int(math.floor((T_avg/T_Lim)/0.2)) #	

	T_avg=float(SUN_RISE[strAddress])
	x=int(math.floor((T_avg/T_Lim)/0.2)) #	
	
	if y> 4:
		y = 4
		
	if x> 4:
		x = 4	
	
	return ((y*5)+x)

def postReward(RefQA):
	global d_lambda
	global rvWindow
	global LastSim
	global Card_Chosen
	global PosRef_b4
	global T_cc_b4	
	global df_QDF
	global gamma
	global Post_Chosen
	global Col_Alert
	
	#REWARD PROCESS
	R_eps=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[0])*w_eps
	R_oga=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[1])*w_oga
	R_0=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[2])*w_0
	
	R_net=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[3])
	Col_penalty = float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()[4])
	
	if Col_penalty>0:
		Col_Alert=True
		print("Closer than close, penalising likelihood of collision")
	else:
		Col_Alert=False
	
	if RefQA== "Check":
		return
	r_x=R_eps+R_oga+R_0+R_net-Col_penalty
	
	nCount = float(df_QDF.loc[PosRef_b4][Card_Chosen][1][Post_Chosen][T_cc_b4])					
	df_QDF.loc[PosRef_b4][Card_Chosen][1][Post_Chosen][T_cc_b4] = (nCount+1.0)
	r_prime = r_x + gamma*RefQA  

	#UPDATE the right card in the correct box
	df_QDF.loc[PosRef_b4][Card_Chosen][0][Post_Chosen][T_cc_b4]= round(((r_prime-df_QDF.loc[PosRef_b4][Card_Chosen][0][Post_Chosen][T_cc_b4])/(nCount+1.0))+((nCount/(nCount+1.0))*(df_QDF.loc[PosRef_b4][Card_Chosen][0][Post_Chosen][T_cc_b4])),4)

intStartAt = 1
if len(sys.argv) >1:
	intStartAt = int(sys.argv[1])

gamma = 0.8
alpha = 0.2


d_lambda=5
d_tol=0.05*d_lambda
w_eps=-0.5
w_oga=-0.1
w_0=0.25

FNULL = open(os.devnull, 'w')
K_Count = 0

Col_Alert=False

if os.path.isfile("QMecMigrate_V8_Policy"):
	fleNme = 'QMecMigrate_V8_Policy'
	fleIn = open(r''+fleNme+'', 'rb')
	df_QDF = pickle.load(fleIn)
	fleIn.close()
else:
	list_all = []
	for k in range(0,(5*5)): #Number of GammaN, GammaP coordinates [Bubble]
		lista = []
		for counta in range(0,3): #For No Migrate option checks at Call Act=0			            
			lista.append([np.zeros((Max_Range,5*5)),np.zeros((Max_Range,5*5))])
		list_all.append(lista)  

	df_QDF = pd.DataFrame(data=list_all)


if os.path.isfile("MecQueueLog") or os.path.isfile("MecPlatoonLog") :
	call("./startLog.sh",shell=True)
	print('Rewriting history...')
	
LastSim = 0

T_cc=0
T_cc_b4 = 0

ComD=0
r_x = 0

blnSameHost=False

SwitchCardPos=0

SwitchGracePeriod=20
N_Cars=30
while True:
	if K_Count%10 == 0:
		fleNme = 'QMecMigrate_V8_Policy'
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
		elif (currTime-LastSim) >= rvWindowIntent and currTime>SwitchGracePeriod:
			rvWindow=currTime-LastSim
			LastSim=currTime		
			break
		else:
			time.sleep(0.1)
			
		if timeOutCounter>100:			
			postReward("Check")
			print('LastSim =' + str(LastSim) + ", collision Alert = "+str(Col_Alert))
			if Col_Alert and (LastSim>SwitchGracePeriod):
				postReward(-10)			
			
			fleNme = 'QMecMigrate_V8_Policy'
			fleOut = open(r''+fleNme+'', 'wb')
			pickle.dump(df_QDF, fleOut)
			fleOut.close()
			exit()	
	
	mec_list=[]
	#Tavg_list=[]
	T_ref_list=[]
	T_prev_stats=[]
	T_MigList=[]
	T_Perf_Ratio=[]
	
	strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
	for mecHost in check_output(['./getPlacementOptions.sh',str(LastSim),str(rvWindow*1)]).strip().split('\n'): #Carry out implicit moving average by extending lookback by several widows to accentuate differences in mecHost traffic+processing capabilities		
		T_Mig=float(check_output(['./getMigTime.sh',strMecHostAddress,mecHost.split()[0],str(N_Cars*1)]))
		T_Mig=0.01 if T_Mig<0.0 else T_Mig
		if mecHost.split()[0]==strMecHostAddress:
			T_Mig=0.0
		
		if (float(mecHost.split()[2]) + T_Mig) < T_Tol or (mecHost.split()[0]==strMecHostAddress):
			mec_list.append(mecHost.split()[0])
			#Tavg_list.append(float(mecHost.split()[1]))
			strLastStats=check_output(['./getPrevStats.sh',str(LastSim),str(rvWindow*1),mecHost.split()[0]])			
			T_prev_stats.append(float(strLastStats))
			T_ref_list.append(float(mecHost.split()[2]))
			T_MigList.append(T_Mig)
			T_Perf_Ratio.append(check_output(['./getHostPower.sh',str(LastSim),str(rvWindow),mecHost.split()[0],strMecHostAddress]).split())
			
	#SUN_DOWNERS = dict(zip(mec_list,Tavg_list))
	#SUN_DOWNERS = OrderedDict(sorted(SUN_DOWNERS.items(), key=lambda x: x[1]))
	
	SUN_UP = dict(zip(mec_list,T_ref_list))
	SUN_UP = OrderedDict(sorted(SUN_UP.items(), key=lambda x: x[1]))
	
	SUN_RISE = dict(zip(mec_list,T_prev_stats))
	SUN_RISE = OrderedDict(sorted(SUN_RISE.items(), key=lambda x: x[1]))
	
	MIG_DICT = dict(zip(mec_list,T_MigList))
	MIG_DICT = OrderedDict(sorted(MIG_DICT.items(), key=lambda x: x[1]))
	
	MEC_CAP = dict(zip(mec_list,T_Perf_Ratio))
	MEC_CAP = OrderedDict(sorted(MEC_CAP.items(), key=lambda x: x[1]))
	
	sys.stdout.flush()
	
	strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
	
	visit_Lim=len(SUN_UP)*20 
		
	print("LastSim: " + str(LastSim) + " d_lambda: " + str(d_lambda))
	Gammas=check_output(['./getGammas.sh',str(LastSim),str(d_lambda),str(rvWindow)]).strip().split()
	
	GammaN = int(math.floor((round(float(Gammas[0]),3)*1000)/200))
	GammaP = int(math.floor((round(float(Gammas[1]),3)*1000)/200))
	
	if GammaN > 4: 
		GammaN = 4
		
	if GammaP > 4: 
		GammaP = 4
	
	PosRef=GammaN+((1000/200)*GammaP) # Get Bubble
	ComD= get_AlphaBeta(strMecHostAddress,0)
	T_cc=get_Tcc(strMecHostAddress)
	
	if K_Count > intStartAt:		
		postReward(df_QDF.loc[PosRef][1][0][ComD][T_cc])
		
		print("df_QDF.loc["+str(PosRef_b4)+"]["+str(Card_Chosen)+"][1]["+str(Post_Chosen)+"]["+str(T_cc_b4) +"] = " + str(df_QDF.loc[PosRef_b4][Card_Chosen][1][Post_Chosen][T_cc_b4]))
		print("{PosRef},ComD,T_cc = {" + str(PosRef) + "}," + str(ComD) + "," + str(T_cc))			
	
	#PICK CARD
	print("This is SUN_RISE...") 
	print SUN_RISE
	
	print("This is SUN_UP...") 
	print SUN_UP
	print("This is MIG_DICT...") 
	print MIG_DICT
	x_sum = 0.0
	strAll=""
	
	cells_checked=0
	for x in SUN_UP:				
		y= get_AlphaBeta(x,MIG_DICT[x])		
		strNowThis= "{" + str(PosRef) + "}," + str(SwitchCardPos) + "," + str(y) + "," + str(get_Tcc(x)) + " # "		
		if strAll.find(strNowThis) == -1:
			# Ensure that excess visitations to a state don't prematurely show convergence
			if df_QDF.loc[PosRef][SwitchCardPos][1][y][get_Tcc(x)] < 20.0: 
				x_sum += df_QDF.loc[PosRef][SwitchCardPos][1][y][get_Tcc(x)]
			else:
				x_sum += 20.0
			print("{" + str(PosRef) + "}," + str(SwitchCardPos) + "," + str(y) + "," + str(get_Tcc(x)) +" = " + str(df_QDF.loc[PosRef][SwitchCardPos][1][y][get_Tcc(x)]))
				
			strAll += strNowThis
			cells_checked+=1			
		else:
			print( "Card already counted : " + strNowThis )
				
	epsilon = 1-(x_sum/(cells_checked*20)) #Limit randomness to available options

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
			keys = SUN_UP.keys()
			random.shuffle(keys)
			for x in keys:
				y= get_AlphaBeta(x,MIG_DICT[x])
				if y>-1:					
					if df_QDF.loc[PosRef][SwitchCardPos][0][y][get_Tcc(x)] > max_reward: # First check with Migration options
						pickAct = intIndex
						max_reward = df_QDF.loc[PosRef][SwitchCardPos][0][y][get_Tcc(x)] 
						
				intIndex=intIndex+1			
			print("Acting GREEDILY pickAct = " + str(pickAct)) 			
	else:
		x_act = np.zeros(len(SUN_UP))
		
		#WEIGHTED FAIR EXPLORATION
		abs_sum = 0.0
		for x in SUN_UP:
			y= get_AlphaBeta(x,MIG_DICT[x])
			if y>-1:				
				abs_sum += abs(df_QDF.loc[PosRef][SwitchCardPos][0][y][get_Tcc(x)])
						
		intIndex=0		
		strChecker=""
		if x_sum  > 0:
			for x in SUN_UP:
				y= get_AlphaBeta(x,MIG_DICT[x])
				if y>-1:
					visitCount = 20 if df_QDF.loc[PosRef][SwitchCardPos][1][y][get_Tcc(x)]  > 20 else df_QDF.loc[PosRef][SwitchCardPos][1][y][get_Tcc(x)] 
					x_act[intIndex] = (1-np.tanh((visitCount/x_sum)))*((df_QDF.loc[PosRef][SwitchCardPos][0][y][get_Tcc(x)])+abs_sum) #*						
					strChecker+=str(x_act[intIndex] ) + " "					
				intIndex=intIndex+1
			print("x_act = "+strChecker)
		else:
			arr_Consider=[]
			if len(SUN_UP)>1:
				for x in SUN_UP:
					y= get_AlphaBeta(x,MIG_DICT[x])
					if y>-1:
						arr_Consider.append(intIndex)
					intIndex=intIndex+1
			else:
				arr_Consider = range(0,len(x_act))
		if sum(x_act) > 0:
			arr_Consider = np.concatenate([np.ones(int(round((x/sum(x_act)),3)*1000))*(i-1) for i,x in enumerate(x_act,1)])
		
		pickAct = int(arr_Consider[np.random.randint(len(arr_Consider), size=1)[0]])
		print("Acting RANDOMLY pickAct = " + str(pickAct)) 
	
	Elegi_MEC_Address=[k for i,k in enumerate(SUN_UP,1)][pickAct]		
	Elegi_MEC_Host=SERVERS.keys()[list(SERVERS.values()).index(Elegi_MEC_Address)]
	
	print("Current MEC Host =" + strMecHostAddress +", Elected MEC Host = " + str(Elegi_MEC_Address) +"\n")
	
	
	
	Post_Chosen=get_AlphaBeta(Elegi_MEC_Address,MIG_DICT[Elegi_MEC_Address])
	Card_Chosen=SwitchCardPos
	call("echo " + str(currTime) + " " + Elegi_MEC_Host + " " +  str(PosRef) + " " + str(Card_Chosen)  + " " + str(Post_Chosen)  + " " + str(T_cc) + " " + str(epsilon) + " >> MigEpsilons",shell=True)
	if strMecHostAddress != Elegi_MEC_Address: # ONLY communicate to OMNET if change is made otherwise let it be
		#Commit Change to OMNET Simulation
		call("echo " + Elegi_MEC_Host + " > quo_MecHost.tmp; ./writeBack.sh ",shell=True)
		call("echo " + str(currTime) + " " + Elegi_MEC_Host + " " +  str(PosRef) + " " + str(Card_Chosen)  + " " + str(T_cc)  + " " + str(eps_act) + " " + str(epsilon) + " >> MovedMecHosts",shell=True)
	
	sys.stdout.flush()

	#Save priors, form coordinates of Q(S,A)	
	T_cc_b4 = T_cc
	PosRef_b4=PosRef
	
	strPreviousMEC=strMecHostAddress
	
	sys.stdout.flush()
	time.sleep(0.5)

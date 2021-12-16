#!/usr/bin/python

from socket import AF_INET, socket, SOCK_STREAM
from threading import Thread
from subprocess import call
from subprocess import check_output
from collections import OrderedDict
from scipy.stats import norm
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
import fcntl #file control module

strPreviousMEC="192.168.0.189"

rvWindowIntent = 20
rvWindow = rvWindowIntent

SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.181','meHost2.virtualisationInfrastructure':'192.168.0.185','meHost3.virtualisationInfrastructure':'192.168.0.189','meHost4.virtualisationInfrastructure':'192.168.0.193','meHost5.virtualisationInfrastructure':'192.168.0.197','meHost6.virtualisationInfrastructure':'192.168.0.201'}

E_LIST= {'192.168.0.181':'eNodeB1','192.168.0.185':'eNodeB2','192.168.0.189':'eNodeB3','192.168.0.193':'eNodeB4','192.168.0.197':'eNodeB5','192.168.0.201':'eNodeB6'}

E_LIST=OrderedDict(sorted(E_LIST.items(), key=lambda x: x[1]))

script_dir = os.path.dirname(os.path.abspath(__file__))
rel_path = "../../policy/NormMigrator"
fleNme = os.path.join(script_dir, rel_path)

lstStateUpdates=[]

TransferTimes=np.zeros((6,6))

TransferTimes[2-1][5-1]=1.0
TransferTimes[5-1][2-1]=1.0

TransferTimes[2-1][3-1]=1.0
TransferTimes[3-1][2-1]=1.0

TransferTimes[4-1][6-1]=1.0
TransferTimes[6-1][4-1]=1.0

TransferTimes[4-1][3-1]=1.0
TransferTimes[3-1][4-1]=1.0

TransferTimes[5-1][6-1]=1.0
TransferTimes[6-1][5-1]=1.0


print("Path to policy File: " + str(fleNme))

def SaveToFile():	
	global df_QDF
	global fleNme
	
	with open(fleNme, "wb") as fleOut:
		#lock the file 
		fcntl.flock(fleOut, fcntl.LOCK_EX | fcntl.LOCK_NB)
		df_QDF.to_pickle(fleOut)
		print("Simulation writing Policy") 
		fcntl.flock(fleOut, fcntl.LOCK_UN)
		
def MapToDF():
	global df_QDF
	global box_Pos
	global LastSim
	global rvWindow
	global strPreviousMEC
	global strMecHostAddress
	
	print("LastSim: " + str(LastSim) + ", rvWindow: " + str(rvWindow))
			
	data_in=check_output(['./getUpstreamStats.sh',str(LastSim),str(rvWindow),strPreviousMEC]).split('\n')
	
	data=data_in[:len(data_in)-1]
	data=np.array(data_in[:len(data_in)-1],float).tolist()
	mean1, var1 = norm.fit(data)
	
	data_in=check_output(['./getProcStats.sh',str(LastSim),str(rvWindow),strPreviousMEC]).split('\n')
	
	data=data_in[:len(data_in)-1]
	data=np.array(data_in[:len(data_in)-1],float).tolist()
	mean2, var2 = norm.fit(data)
	
	if np.isnan(mean1) or np.isnan(mean2): return
		
	meanAll=mean1+mean2
	varAll=var1+var2
		
	row_Pos=E_LIST.keys().index(strPreviousMEC)
	col_Pos=E_LIST.keys().index(strMecHostAddress)				
	
	n=df_QDF.loc[box_Pos][1][row_Pos][col_Pos]
	
	if df_QDF.loc[box_Pos][0][row_Pos][col_Pos]==None:
		MeanNu=meanAll
		VarNu=varAll
	else:
		if [np.isnan(j) for j in df_QDF.loc[box_Pos][0][row_Pos][col_Pos]][0]:
			MeanNu=meanAll
			VarNu=varAll
		else:
			mu_b4=df_QDF.loc[box_Pos][0][row_Pos][col_Pos][0]
			var_b4=df_QDF.loc[box_Pos][0][row_Pos][col_Pos][1]
			MeanNu=(n*mu_b4+meanAll)/(n+1)
			VarNu=meanAll**2/(n+1)+(n/(n+1))*(var_b4+mu_b4**2)-MeanNu**2
	
	print("MeanNu = "+str(MeanNu) + " " + "VarNu = "+str(VarNu))
	df_QDF.loc[box_Pos][0][row_Pos][col_Pos]=(MeanNu,VarNu)
	df_QDF.loc[box_Pos][1][row_Pos][col_Pos]=n+1

df_QDF=None
if os.path.isfile(fleNme):	
	fleIn = open(r''+fleNme+'', 'rb')
	df_QDF = pickle.load(fleIn)
	fleIn.close()
else:
	list_all = []
	for k in range(0,19):
		list_all.append([np.empty((6,6), dtype=object),np.zeros((6,6))])
	df_QDF = pd.DataFrame(data=list_all)

blnSameHost=False
SwitchCardPos=0
SwitchGracePeriod=30
N_Cars=30

LastSim = 0
K_Count = 0

Run_TimeStamp=int((time.time() + 0.5) * 1000)
while True:
	K_Count += 1
	
	if K_Count%5==0:
		SaveToFile()
	
	timeOutCounter=0
	strLastQ=""
	timeLastCheck=0
	strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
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
			
			if K_Count>1:
				MapToDF()
			
			break
		else:
			time.sleep(0.1)
			
		if timeOutCounter>100:
			MapToDF()
			SaveToFile()
			exit()
	

	box_Pos=int((LastSim-31)/20.0)
	row_Pos=E_LIST.keys().index(strMecHostAddress)
	col_Chosen=row_Pos
	blnNone=False
	for i,x in enumerate(df_QDF.loc[box_Pos][0][row_Pos]):
		if x==None:
			col_Chosen = i
			blnNone=True
			break
		else:
			if [np.isnan(j) for j in x][0]:
				col_Chosen = i
				blnNone=True
				break
	
	if blnNone:
		Elegi_MEC_Address=E_LIST.keys()[col_Chosen]
	else:
		arrTimes=[]
		for i,x in enumerate(df_QDF.loc[box_Pos][0][row_Pos]):
			coreTime=0.0
			if TransferTimes[row_Pos][i]!=0.0:
				coreTime=np.random.exponential(TransferTimes[row_Pos][i])/1e3
			if row_Pos==i:
				selfTime=0.0
			else:
				selfTime=50.0/1e6
			arrTimes.append(np.random.normal(x[0], x[1])+coreTime+selfTime)
		col_Chosen = np.argmin(arrTimes)
		
		Elegi_MEC_Address=E_LIST.keys()[col_Chosen]
		print(str(arrTimes))
		print("Current MEC Host =" + strMecHostAddress +", Elected MEC Host = " + str(Elegi_MEC_Address) +"\n")	
	
	Elegi_MEC_Host=SERVERS.keys()[list(SERVERS.values()).index(Elegi_MEC_Address)]
	if strMecHostAddress != Elegi_MEC_Address: # ONLY communicate to OMNET if change is made otherwise let it be
		#Commit Change to OMNET Simulation
		call("echo " + Elegi_MEC_Host + " > quo_MecHost.tmp; ./writeBack.sh ",shell=True)
		call("echo " + str(currTime) + " " + Elegi_MEC_Host + " " +  str(box_Pos)  + " " + str(col_Chosen)  + " " + str(int(not blnNone)) +"  >> MovedMecHosts",shell=True)
	
	sys.stdout.flush()

	strPreviousMEC=strMecHostAddress
	time.sleep(0.1)

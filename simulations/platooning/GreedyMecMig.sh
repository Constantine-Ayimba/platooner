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

#SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.77','meHost2.virtualisationInfrastructure':'192.168.0.81','meHost3.virtualisationInfrastructure':'192.168.0.85'}
SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.53','meHost2.virtualisationInfrastructure':'192.168.0.57'}

Max_Range = 25 #Action space
rvWindowIntent = 30
rvWindow = rvWindowIntent

#PICK GREEDY ACTION
intPick=0
if len(sys.argv) >1:
	intPick = int(sys.argv[1])



T_Lim=0.01 #max average proc delay in Seconds
T_Tol = 0.05 #Max tolerable communication delay
	
LastSim = 0

blnSameHost=False

SwitchGracePeriod=100
N_Cars=15
while True:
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
			print('LastSim =' + str(LastSim))
			exit()	
	
	mec_list=[]
	T_ref_list=[]
	T_MigList=[]
	T_Perf_Ratio=[]
	
	strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
	for mecHost in check_output(['./getPlacementOptions.sh',str(LastSim),str(rvWindow*1)]).strip().split('\n'): #Carry out implicit moving average by extending lookback by several widows to accentuate differences in mecHost traffic+processing capabilities		
		T_Mig=float(check_output(['./getMigTime.sh',strMecHostAddress,mecHost.split()[0],str(N_Cars*1)]))
		T_Mig=0.005 if T_Mig<0.0 else T_Mig 
		T_Mig=0.0 if mecHost.split()[0]==strMecHostAddress else T_Mig
		if (float(mecHost.split()[2]) + T_Mig) < T_Tol or (mecHost.split()[0]==strMecHostAddress):
			mec_list.append(mecHost.split()[0])			
			T_ref_list.append(float(mecHost.split()[2]))
			T_MigList.append(T_Mig)
			perfD=check_output(['./getHostPower.sh',str(LastSim),str(rvWindow),mecHost.split()[0],strMecHostAddress]).split()
			if float(perfD[1])>=0:
				T_Perf_Ratio.append(float(perfD[0])*float(perfD[1]))
			else:
				T_Perf_Ratio.append((1.0-float(perfD[0]))*float(perfD[1]))
			
	SUN_UP = dict(zip(mec_list,T_ref_list))
	SUN_UP = OrderedDict(sorted(SUN_UP.items(), key=lambda x: x[1]))
	
	MIG_DICT = dict(zip(mec_list,T_MigList))
	MIG_DICT = OrderedDict(sorted(MIG_DICT.items(), key=lambda x: x[1]))
	
	MEC_CAP = dict(zip(mec_list,T_Perf_Ratio))
	MEC_CAP = OrderedDict(sorted(MEC_CAP.items(), key=lambda x: x[1]))
	
	print "LastSim = "+str(LastSim)
	print("This is SUN_UP...") 
	print SUN_UP
	
	print("This is MEC_CAP...") 
	print MEC_CAP
	
	print("This is MIG_DICT...") 
	print MIG_DICT
	
	sys.stdout.flush()
	
	Elegi_MEC_Address=strMecHostAddress
	if intPick==0:
		# Choose the more powerful machine
		y=MEC_CAP[strMecHostAddress] 		
		print("x= " + strMecHostAddress + " y = "+str(y)) 
		for x in MEC_CAP:				
			if MEC_CAP[x]>y: 
				print("x= " + str(x) + " y = "+str(MEC_CAP[x])) 
				Elegi_MEC_Address=x
				y=MEC_CAP[x]		
	else:
		# Choose less busy machine
		y=SUN_UP[strMecHostAddress] 
		print("x= " + strMecHostAddress + " y = "+str(y)) 
		for x in SUN_UP:				
			if (SUN_UP[x]+MIG_DICT[x])<y:
				y=SUN_UP[x]+MIG_DICT[x]
				print("x= " + str(x) + " y = "+str(y)) 
				Elegi_MEC_Address=x
				
	
	Elegi_MEC_Host=SERVERS.keys()[list(SERVERS.values()).index(Elegi_MEC_Address)]
	
	print("Current MEC Host =" + strMecHostAddress +", Elected MEC Host = " + str(Elegi_MEC_Address) +"\n")
	
	if strMecHostAddress != Elegi_MEC_Address: # ONLY communicate to OMNET if change is made otherwise let it be
		#Commit Change to OMNET Simulation
		call("echo " + Elegi_MEC_Host + " > quo_MecHost.tmp; ./writeBack.sh ",shell=True)
		call("echo " + str(currTime) + " " + Elegi_MEC_Host + " > GreedyMoves",shell=True)	
		
	sys.stdout.flush()
	time.sleep(1.0)

#!/usr/bin/python

from socket import AF_INET, socket, SOCK_STREAM
from threading import Thread
from subprocess import call
from subprocess import check_output
from collections import OrderedDict
from scipy import signal
import datetime
import time
import sys
import random
import math
import numpy as np, pandas as pd
import os
import os.path
import subprocess


#SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.192.168.0.157','meHost2.virtualisationInfrastructure':'192.168.0.81','meHost3.virtualisationInfrastructure':'192.168.0.161'}
SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.181','meHost2.virtualisationInfrastructure':'192.168.0.185','meHost3.virtualisationInfrastructure':'192.168.0.189','meHost4.virtualisationInfrastructure':'192.168.0.193','meHost5.virtualisationInfrastructure':'192.168.0.197','meHost6.virtualisationInfrastructure':'192.168.0.201'}

E_LIST= {'192.168.0.181':'eNodeB1','192.168.0.185':'eNodeB2','192.168.0.189':'eNodeB3','192.168.0.193':'eNodeB4','192.168.0.197':'eNodeB5','192.168.0.201':'eNodeB6'}
K_Count = 0
LastSim = 0

rvWindowIntent = 20
rvWindow = rvWindowIntent
SwitchGracePeriod=30

MigFile= ""
if len(sys.argv) >1:
	MigFile = sys.argv[1]
else:
	print("Please supply Migration File")
	exit()

Run_TimeStamp=int((time.time() + 0.5) * 1000)
while True:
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
			
		if timeOutCounter>3000:
			print("Lights out LastSim@ "+str(LastSim))
			exit()
	
	strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
	strCurrentMEC = SERVERS.keys()[list(SERVERS.values()).index(strMecHostAddress)]
		
	Elegi_MEC_Host=check_output(['./getMigReplay.sh',str(MigFile),str(LastSim),strCurrentMEC]).strip().split('\n')[0]	
	Elegi_MEC_Address=SERVERS[Elegi_MEC_Host]	
	print("LastSim = " + str(LastSim) +"\n")
	
	print("Current MEC Host =" + strMecHostAddress +", Elected MEC Host = " + str(Elegi_MEC_Address) +"\n")	
	sys.stdout.flush()

	if strCurrentMEC != Elegi_MEC_Host: # ONLY communicate to OMNET if change is made otherwise let it be
		#Commit Change to OMNET Simulation
		call("echo " + Elegi_MEC_Host + " > quo_MecHost.tmp; ./writeBack.sh ",shell=True)
		call("echo " + str(currTime) + " " + Elegi_MEC_Host + " " + " >> MovedMecHosts_FollowME",shell=True)	
	
	time.sleep(0.5)

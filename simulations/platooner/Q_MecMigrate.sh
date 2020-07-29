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

intStartAt = 2
if len(sys.argv) >1:
	intStartAt = int(sys.argv[1])


gamma = 0.8
alpha = 0.2
beta = -0.001 # -0.01
theta = 10.0 # 1.0
Pb_max = 0.001

SERVERS = {'meHost1.virtualisationInfrastructure':'192.168.0.77','meHost2.virtualisationInfrastructure':'192.168.0.81','meHost3.virtualisationInfrastructure':'192.168.0.85'}
Max_VM = len(SERVERS)

Max_Range = 5 #Action space
action_arr=range(-int(math.floor(Max_Range/2.0)),int(math.ceil(Max_Range/2.0)))
visit_Lim = Max_Range*10;
epsilon_min = 0.0
epsilon = 1.0

T_Lim=0.09 #max average delay in Seconds
d_lambda=5
d_tol=0.05*d_lambda
w_eps=-0.5
w_oga=-0.25
w_0=0.25

FNULL = open(os.devnull, 'w')
K_Count = 0


if os.path.isfile("Q_MecMigrate_V1_Policy"):
	fleNme = 'Q_MecMigrate_V1_Policy'
	fleIn = open(r''+fleNme+'', 'rb')
	df_QDF = pickle.load(fleIn)
	fleIn.close()
else:
	list_all = []
	for k in range(0,Max_Range):
		lista = []
		for x in range(0,Max_Range):
			lista.append([np.zeros((5,5)),np.zeros((5,5))])		
		list_all.append(lista)
	df_QDF = pd.DataFrame(data=list_all)

	
LastSim = 0.0

T_ref=0
r_x = 0
while True:
	if K_Count%10 == 0:
		fleNme = 'Q_MecMigrate_V1_Policy'
		fleOut = open(r''+fleNme+'', 'wb')
		pickle.dump(df_QDF, fleOut)
		fleOut.close()

	K_Count += 1
	
	while True:
		currTime=0
		try:
			strQ=check_output(['./getLastSim.sh']).strip()
		except subprocess.CalledProcessError as e:
			strQ=""
		
		if len(strQ)>0:
			currTime=int(float(strQ))
			
			
		if (currTime-LastSim) < 0:
			LastSim=0
		elif (currTime-LastSim) >= 30:
			LastSim=currTime
			break
		else:
			time.sleep(0.01)
	
	#Pick container box
	if K_Count > 1:
		strMecHostAddress=SERVERS[check_output(['./getServingMEC.sh']).strip()]
		T_avg=float(check_output(['./getCurrentRef.sh',str(LastSim),strMecHostAddress]).strip())
		T_ref=int(math.floor((round((T_avg/T_Lim),3)*1000)/200)) #Max_Range=5

	if T_ref>=Max_Range:
		T_ref = Max_Range-1
	#print("T_ref = " + str(T_ref) + " @ " + str(strTimeStamp))
	
	mec_list=[]
	Tavg_list=[]
	
	for mecHost in check_output(['./getPlacementOptions.sh',str(LastSim)]).strip().split('\n'):
		if float(mecHost.split()[1]) < T_Lim:
			mec_list.append(mecHost.split()[0])
			Tavg_list.append(float(mecHost.split()[1]))
		
	SUN_DOWNERS = dict(zip(mec_list,Tavg_list))
	SUN_DOWNERS = OrderedDict(sorted(SUN_DOWNERS.items(), key=lambda x: x[1]))
	sys.stdout.flush()
	
	print("LastSim: " + str(LastSim) + " d_lambda: " + str(d_lambda))
	Gammas=check_output(['./getGammas.sh',str(LastSim),str(d_lambda)]).strip().split()
	
	sa_b4 = int(math.floor((round(float(Gammas[0]),3)*1000)/200))
	sa_after = int(math.floor((round(float(Gammas[1]),3)*1000)/200))
		
	if K_Count > intStartAt:
		#REWARD PROCESS
		R_eps=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda)]).strip().split()[0])*w_eps
		R_oga=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda)]).strip().split()[1])*w_oga
		R_0=float(check_output(['./getRewards.sh',str(LastSim),str(d_lambda)]).strip().split()[2])*w_0
		
		r_x=R_eps+R_oga+R_0
		
		nCount = float(df_QDF.loc[T_ref_b4][T_ref][1][sa_b4_b4][sa_b4])
		df_QDF.loc[T_ref_b4][T_ref][1][sa_b4_b4][sa_b4] = (nCount+1.0)

		r_prime = r_x + gamma*(df_QDF.loc[T_ref][T_ref][0][sa_b4][sa_after])

		#UPDATE the right card in the correct box
		df_QDF.loc[T_ref_b4][T_ref][0][sa_b4_b4][sa_b4] = round(((r_prime-df_QDF.loc[T_ref_b4][T_ref][0][sa_b4_b4][sa_b4])/(nCount+1.0))+((nCount/(nCount+1.0))*(df_QDF.loc[T_ref_b4][T_ref][0][sa_b4_b4][sa_b4])),4)
		
		print("{T_ref},sa_b4,sa_after = {" + str(T_ref) + "}," + str(sa_b4) + "," + str(sa_after))
	
	print("This is Sundowners \n") 
	print SUN_DOWNERS
	x_sum = 0
	for x in SUN_DOWNERS:
		y=int(math.floor((round((float(SUN_DOWNERS[x])/T_Lim),3)*1000)/200))
		x_sum += df_QDF.loc[T_ref][y][1][sa_b4][sa_after]

	prev_epsilon = epsilon
	epsilon = 1-(x_sum/(visit_Lim+0.0))

	if round(epsilon,1) <= 0.0:
		epsilon = epsilon_min #0.001

	print("K_Count :" + str(K_Count))
	print("epsilon @" + str(epsilon))
	
	eps_act = int(np.concatenate((np.ones(int(round((1-epsilon)*1000))),np.zeros(int(round(epsilon*1000)))),axis=0)[np.random.randint(1000, size=1)[0]])
	print("eps Val = "+str(eps_act))
	sys.stdout.flush()
	callAct = 0

	if eps_act == 1:
		pickAct = 0
		if K_Count > 1:
			max_reward=-1000.00
			intIndex=0
			for x in SUN_DOWNERS:
				y=int(math.floor((round((float(SUN_DOWNERS[x])/T_Lim),3)*1000)/200))				
				if df_QDF.loc[T_ref][y][0][sa_b4][sa_after] > max_reward:
					pickAct = intIndex
					max_reward = df_QDF.loc[T_ref][y][0][sa_b4][sa_after]
				intIndex=intIndex+1
			print("Acting GREEDILY pickAct = " + str(pickAct))
			#call("echo " + currTime + " " + str(sa_b4) + " " + str(sa_after) + " " + str(T_ref) + " " + str(act_now[pickAct]) + " >> " + str(datetime.datetime.now().strftime ("%Y%m%d")) + "_MANOQ_PolMon",shell=True)
	else:
		x_act = np.zeros(len(SUN_DOWNERS))
		
		#WEIGHTED FAIR EXPLORATION
		abs_sum = 0.0
		for x in SUN_DOWNERS:
			y=int(math.floor((round((float(SUN_DOWNERS[x])/T_Lim),3)*1000)/200))
			abs_sum += abs(df_QDF.loc[T_ref][y][0][sa_b4][sa_after])

		intIndex=0
		if x_sum  > 0:
			for x in SUN_DOWNERS:
				y=int(math.floor((round((float(SUN_DOWNERS[x])/T_Lim),3)*1000)/200))
				x_act[intIndex] = (1-np.tanh((df_QDF.loc[T_ref][y][1][sa_b4][sa_after]/x_sum)))*((df_QDF.loc[T_ref][y][0][sa_b4][sa_after])+abs_sum)				
				intIndex=intIndex+1

			print str(x_act)
		if sum(x_act) > 0:
			arr_Consider = np.concatenate([np.ones(int(round((x/sum(x_act)),3)*1000))*(i-1) for i,x in enumerate(x_act,1)])
		else:
			arr_Consider = range(0,len(x_act))

		pickAct = int(arr_Consider[np.random.randint(len(arr_Consider), size=1)[0]])
		print("Acting RANDOMLY pickAct = " + str(pickAct))
	
	Elegi_MEC_Address=[k for i,k in enumerate(SUN_DOWNERS,1)][pickAct]	
	Elegi_MEC_Host=SERVERS.keys()[list(SERVERS.values()).index(Elegi_MEC_Address)]
	
	print("Elected MEC Host = " + str(Elegi_MEC_Host))
	
	#Commit Change to OMNET Simulation
	call("echo " + Elegi_MEC_Host + " > quo_MecHost.tmp; ./writeBack.sh ",shell=True)
		
	#call("echo " + strTimeStamp + " " + str(sa_b4) + " " + str(sa_after) + " " + str(T_ref) + " " + str(act_now[pickAct]) + " >> " + str(datetime.datetime.now().strftime ("%Y%m%d")) + "_MANOQ_AllMon",shell=True)

	#print(strDamper+"callAct = " + str(callAct))
	sys.stdout.flush()

	#Save priors, form coordinates of Q(S,A)
	T_ref_b4 = T_ref

	#Save third in line blocking for different traffic rate training
	sa_b4_b4 = sa_b4
	sa_b4 = sa_after
	
	sys.stdout.flush()

	time.sleep(0.1)

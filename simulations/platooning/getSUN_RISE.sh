#!/usr/bin/python
from subprocess import check_output
import numpy as np
import sys

if len(sys.argv) >1:
	hostName = str(sys.argv[1])
	startTime = str(sys.argv[2])
	stopTime = str(sys.argv[3])
else:
	exit()

lista_X=[]
lista_Y=[]
for record in check_output(['./getM.sh',hostName,startTime,stopTime]).strip().split('\n'):
	lista_X.append(float(record.split()[0]))
	lista_Y.append(float(record.split()[1]))

#se_Mean=np.std(lista_Y, ddof=1) / np.sqrt(np.size(lista_Y))

m, b = np. polyfit(lista_X, lista_Y, 1) 


m_Up=abs(m)
if m_Up<1:
	countDown=4
	while m_Up<1:
		m_Up=m_Up*10
		countDown=countDown-1
	if countDown<0:
		countDown=0
		m_Up=0
else:
	countDown=4
	while m_Up>10:
		m_Up=m_Up/10.0
		countDown=countDown+1
	if countDown>5:
		countDown=5
		m_Up=10


if m>0:
	print str(m) + " " + str(countDown) + " "  +str(int((m_Up/2.5)+0.5)) 
else:
	print str(m) + " " + str(countDown) + " "  +str(0-int((m_Up/2.5)+0.5)) 


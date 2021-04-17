#!/usr/bin/python

import numpy as np
print '<scenario>'
for z in range(0,1):
	addendum=(z*500)
	for x in range(0,100):	
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+20*(1-1/(1+np.exp(-x/50.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+25*(1-1/(1+np.exp(-x/100.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost3.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+0.5*np.exp(x/50.0)) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost4.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+x*0.1) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost5.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential(10ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost6.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(10ms,15ms)"/>'
		
		
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(0.5ms)"/>'
		for k in range(3,7):
			print '<set-param t="'+ str(x+addendum)+'" module="meHost'+str(k)+'.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
		
	for x in range(100,200):
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+20*(1-1/(1+np.exp(-x/50.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+25*(1-1/(1+np.exp(-x/100.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost3.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+0.5*np.exp(x/50.0)) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost4.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(25-x*0.1) +'ms)"/>'		
		print '<set-param t="'+ str(x+addendum)+'" module="meHost5.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential(10ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost6.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(10ms,15ms)"/>'
				
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(0.5ms)"/>'
		for k in range(3,7):
			print '<set-param t="'+ str(x+addendum)+'" module="meHost'+str(k)+'.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
		
	for x in range(200,300):
		y=x%200
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+20*(1/(1+np.exp((200-y)/50.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+25*(1-1/(1+np.exp(-x/100.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost3.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+0.5*np.exp((200-y)/50.0)) +'ms)"/>'		
		print '<set-param t="'+ str(x+addendum)+'" module="meHost4.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+y*0.1) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost5.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential(10ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost6.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(10ms,15ms)"/>'
		
		
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(0.5ms)"/>'
		for k in range(3,7):
			print '<set-param t="'+ str(x+addendum)+'" module="meHost'+str(k)+'.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
		
	for x in range(300,400):
		y=x%200
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+20*(1/(1+np.exp((200-y)/50.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+25*(1-1/(1+np.exp(-x/100.0)))) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost3.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5+0.5*np.exp((200-y)/50.0)) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost4.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(25-y*0.1) +'ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost5.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential(10ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost6.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(10ms,15ms)"/>'
		
		
		print '<set-param t="'+ str(x+addendum)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
		print '<set-param t="'+ str(x+addendum)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(0.5ms)"/>'
		for k in range(3,7):
			print '<set-param t="'+ str(x+addendum)+'" module="meHost'+str(k)+'.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential(1.5ms)"/>'
	
	
#for x in range(300,350):	
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.5-1.0/(np.exp(-x/100.0)+1)))+'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-x/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.75*(1.0/(np.exp(-x/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(10ms,25ms)"/>'
#for x in range(350,450):	
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.5-1.0/(np.exp(-x/100.0)+1)))+'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-x/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.5*(1.0/(np.exp(-x/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(5ms,15ms)"/>'
#for x in range(450,500):	
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.5-1.0/(np.exp(-x/100.0)+1)))+'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-x/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.0/(np.exp(-x/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5*(1.5-1.0/(np.exp(-x/100.0)+1)))) +'ms)"/>'	
#for x in range(500,800):
#	y=x%500
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.5-1.0/(np.exp(-y/100.0)+1)))+'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.0/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5*(1.5-1.0/(np.exp(-y/100.0)+1)))) +'ms)"/>'
#for x in range(800,850):
#	y=x%500
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.5-1.0/(np.exp(-y/100.0)+1)))+'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.5*(1.0/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(5ms,15ms)"/>'
#for x in range(850,950):
#	y=x%500
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.5-1.0/(np.exp(-y/100.0)+1)))+'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.75*(1.0/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="uniform(10ms,25ms)"/>'
#for x in range(200,400):
#	y=x%500
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.25*(1.5-1.0/(np.exp(-y/100.0)+1)))+'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.25*(1.0/(np.exp(-y/100.0)+1))) +'ms)"/>'
#	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5*(1.5-1.0/(np.exp(-y/100.0)+1)))) +'ms)"/>'


print '</scenario>'

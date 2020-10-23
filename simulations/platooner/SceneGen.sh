#!/usr/bin/python

import numpy as np
print '<scenario>'

for x in range(0,2000):
	y=x%1000
	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.5-1.0/(np.exp(-y/200.0)+1)))+'ms)"/>'
	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5/(np.exp(-y/200.0)+1))) +'ms)"/>'
	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(1.5*(1.0/(np.exp(-y/200.0)+1))) +'ms)"/>'
	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(5*(1.5*(1.5-1.0/(np.exp(-y/200.0)+1)))) +'ms)"/>'
	
print '</scenario>'

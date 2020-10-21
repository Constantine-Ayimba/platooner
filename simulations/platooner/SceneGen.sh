#!/usr/bin/python

import numpy as np
print '<scenario>'

for x in range(1,1000):
	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.8/(np.sinh(x/100.0)+x)) +'s)"/>'
	print '<set-param t="'+ str(x)+'" module="meHost1.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(1.0/x) +'s)"/>'
	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.procQ" par="serviceTime" value="exponential('+ str(0.8/(np.sinh((1000-x)/100.0)+(1000-x))) +'s)"/>'
	print '<set-param t="'+ str(x)+'" module="meHost2.virtualisationInfrastructure.extSource" par="interArrivalTime" value="exponential('+ str(1.0/(1000-x)) +'s)"/>'
	
print '</scenario>'

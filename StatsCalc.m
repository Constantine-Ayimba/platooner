%close all
clear all
clc
figure
A=load('Stratified_1637070801820_MecPlatoonLog');
A=A(A(:,8)>-1,:);
x=[];
y=[];
StatsSafe=[];
counta=0;
for k=20:20:400
	B=A(A(:,1)==k,8);
	if length(B)>0
		x=[x; B];
		StatsSafe=[StatsSafe;[prctile(x,[1,25,50,75,99]),min(x),max(x)]];			
		y=[y;counta*ones(length(A(A(:,1)==k,8)),1)];
	end
	counta=counta +1;
end 
boxplot(x,y)%,'symbol','')
%xlim([0,37])
%ylim([0,25])
%save('Spacing_Percentiles_15_87.mat','StatsSafe')

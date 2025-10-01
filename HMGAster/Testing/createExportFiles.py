#!/usr/bin/env python

import string,os

f=file('AsterTestingVariables.txt')


replaceVariable=[]
for line in f:
   if ("=" in line):
      replaceVariable.append(map(string.strip,line.split('=')))
   
   
for myfile in os.listdir('.'):
   if myfile.split('.')[-1]=='ini':
      f=open(myfile,'r')
      strfile=f.read()
      for replaceEntry in replaceVariable:
         strfile = string.replace(strfile, replaceEntry[0], replaceEntry[1])
      myfileout=myfile.strip('.ini')
      fout=open(myfileout,'w')
      fout.write(strfile)
      fout.close()
      
      os.system('chmod u+x '+myfileout)
         


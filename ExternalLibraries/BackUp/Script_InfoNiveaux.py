import os,subprocess,sets

listeFichiers=subprocess.Popen(args=["ls | grep mess"], stdout=subprocess.PIPE, shell=True).stdout.readlines()

print "Taille_probleme_initial\tNiveau\tNombre_sommets\tNombre_DDL\tTermes_non_zero\tRemplissage"
for fic in listeFichiers:
   fic=fic.strip()
   nbNiveau=subprocess.Popen(args=["""grep -a -e "Number of initial points" -e "Number of final points" """ +str(fic)+"""| wc -l"""], stdout=subprocess.PIPE, shell=True).stdout.readlines()[0].strip()
   
   neq=subprocess.Popen(args=["""grep -a -e "NOMBRE TOTAL D'EQUATIONS" """ +str(fic)+ """|awk '{print $6}'"""], stdout=subprocess.PIPE, shell=True).stdout.readlines()[0].strip()
   
   listeTmp=subprocess.Popen(args=["""grep -a -e "Number of initial points" -e "Number of final points" """ +str(fic)+""" | awk '{print $6}'"""], stdout=subprocess.PIPE, shell=True).stdout.readlines()
   listeNbSommet=map(int,list(sets.Set(listeTmp)))
   listeNbSommet.sort(reverse=True)
   
   listeTmp=subprocess.Popen(args=["""grep -a -e "^        total: nonzeros" """ +str(fic)+ """ | sed s/=/\ /g | sed s/,/\ /g |awk '{print $3}'"""], stdout=subprocess.PIPE, shell=True).stdout.readlines()
   listeRemplissage=map(int,list(sets.Set(listeTmp)))
   listeRemplissage.sort(reverse=True)
   
   listeTmp=subprocess.Popen(args=["""grep -a -e "^        type=seqaij, rows=" -e "type=aijmumps, rows=" """ +str(fic)+ """ | sed s/=/\ /g | sed s/,/\ /g |awk '{print $4}'"""], stdout=subprocess.PIPE, shell=True).stdout.readlines()
   listeTailleMatrice=map(int,list(sets.Set(listeTmp)))
   listeTailleMatrice.sort(reverse=True)
   
   for index in xrange(len(listeNbSommet)):
      print neq+"\t"+str(index)+"\t"+str(listeNbSommet[index])+"\t"+str(listeTailleMatrice[index])+"\t"+str(listeRemplissage[index])+"\t%.2e" %(float(listeRemplissage[index])/listeTailleMatrice[index]/listeTailleMatrice[index]*100)
     




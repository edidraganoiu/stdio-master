Organizare
-
1. Explicație pentru structura creată (sau soluția de ansamblu aleasă):

* Abordarea generală este cea intuitivă: am creat fişierul so_stdio.c, cu 
implementări pentru funcţiile din header. Am început cu implementarea pentru
Linux, după care am portat funcţionalităţile pe Windows.

Structura SO_FILE conţine toată informaţia de care au nevoie operaţiile pe fişier
şi arată în felul următor:

struct _so_file {
	int/HANDLE fd; // descriptorul de fisier pe linux, handle-ul pe win
	int bufCursor; // cursorul buffer-ului intern - cat s-a scris/citit din buffer
	unsigned char buf[BUFSIZE]; // buffer-ul intern
	int bufCurrentSize; // mărimea buffer-ului intern
	int canRead; // se poate/nu se poate citi din fişier
	int canWrite; // se poate/nu se poate scrie îm fişier
	int lastOpType; // tipul ultimei operaţii executate (scriere/citire/alta)
	int fileOffset; // offset-ul curent în fişierul deschis
	int isEof; // s-a ajuns/nu s-a ajuns la finalul fişierului
	int errors; // numărul de erori întâlnite de la deschiderea fişierului
};

Fiecare metodă face, în varianta minimală propusă, acelaşi lucru precum 
echivalentul său din stdio.h.

* Consider că tema este utilă, reprezentând o bună recapitulare a noţiunilor
din primele laboratoare.

* Cred că implementarea este una destul de eficientă, în special pentru că se
foloseşte mecanismul de buffering, care a fost implementat cu un singur buffer
atât pentru scriere, cât şi pentru citire.


Implementare
-

* Tema este implementată parţial, lipsind implementările funcţiilor so_popen şi 
so_pclose.
* Nu au fost implementate funcţionalităţi extra.
* Nu am întâmpinat dificultăţi majore pe parcursul implementării. Progresul a
fost liniar, iar dificultatea medie. A fost nevoie de atenţie sporită.
* Am descoperit că portarea funcţiilor de lucru cu fişiere de pe Linux pe
Windows si viceversa nu este foarte dificilă.

Cum se compilează și cum se rulează?
-
* Fişierul .c este compilat într-un fişier obiect, apoi compilat într-o bibliotecă
dinamică, folosind utilitarele specifice fiecărei platforme.

Bibliografie
* https://pubs.opengroup.org/onlinepubs/9699919799/functions/fopen.html
* https://stackoverflow.com/questions/17209087/i-wanna-know-the-internal-members-of-struct-file-the-latest-ones
* https://ocw.cs.pub.ro/courses/so/laboratoare/laborator-01
* https://ocw.cs.pub.ro/courses/so/laboratoare/laborator-02
* https://man7.org/linux/man-pages/man2/lseek.2.html
* https://man7.org/linux/man-pages/man2/read.2.html
* https://man7.org/linux/man-pages/man2/write.2.html
* https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilea
* https://docs.microsoft.com/en-us/windows/win32/fileio/opening-a-file-for-reading-or-writing
* https://stackoverflow.com/questions/7964907/is-handle-similar-to-file-descriptor-in-linux
* https://docs.microsoft.com/en-us/troubleshoot/cpp/c2491-define-data-member-dllimport
* https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-writefile#return-value
* https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile#return-value
* https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-setfilepointer#return-value


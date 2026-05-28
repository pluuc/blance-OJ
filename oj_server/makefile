oj_server:oj_server.cc
	
	g++ -o $@ $^ -L/usr/lib64/mysql -std=c++11 -lpthread -lctemplate -ljsoncpp -lmysqlclient
.PHONY:clean
clean:
	rm -f oj_server
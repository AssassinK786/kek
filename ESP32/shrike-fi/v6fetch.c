ln(a, b, c)
char *a, *b, *c;
{
	int n;

	n = 0;
	printf("  ");
	while (*a) {
		printf("%c", *a++);
		n++;
	}
	while (n++ < 23)
		printf(" ");
	printf("%s%s\n", b, c);
}

main()
{
	int tv[2], fd, u, k;
	char buf[16], *d;

	time(tv);
	d = ctime(tv);
	d[24] = 0;
	u = 0;
	fd = open("/etc/utmp", 0);
	if (fd >= 0) {
		while (read(fd, buf, 16) == 16)
			if (buf[0])
				u++;
		close(fd);
	}
	k = 0;
	fd = open("/etc/passwd", 0);
	if (fd >= 0) {
		while (read(fd, buf, 1) == 1)
			if (buf[0] == '\n')
				k++;
		close(fd);
	}
	printf("\n");
	ln(".------------------.", "root on shrike-fi", "");
	ln("| d i g i t a l    |", "-----------------", "");
	ln("| p d p - 1 1 / 70 |", "OS:     ", "UNIX 6th Edition");
	ln("|                  |", "Kernel: ", "rkunix.40 (1975)");
	ln("| o o o o o o o o  |", "CPU:    ", "PDP-11/70 (kek)");
	ln("| = = = = = = = =  |", "Memory: ", "144 KB core");
	ln("| RUN BUS USER     |", "Disks:  ", "2 x RK05 (rk0, rk1)");
	ln("'------------------'", "Host:   ", "ESP32-S3FN8 240 MHz");
	ln("", "Board:  ", "Vicharak Shrike-Fi");
	ln("", "Shell:  ", "/bin/sh");
	printf("%25s%s%d logged in, %d accounts\n", "", "Users:  ", u, k);
	ln("", "Date:   ", d);
	printf("\n");
}

#if 0
/* load the ramdisk no. index to memory... */
void load_ramdisk(int index)
{
    int i;
    unsigned file_pos, memaddr, size_to_skip;

    if ((index < 0) || (index >= ramdiskheader->no_entries))
    {
	mprintf("ramdisk #%d not available !\n", index);
	return;
    }
    for (size_to_skip = 0, i = 0; i < index; i++)
	size_to_skip += ramdiskheader->entry[i].size;

    initrd_end = PAGE0->imm_max_mem;	/* calculate mem-addr for ramdisk */
    initrd_start = initrd_end - ramdiskheader->entry[index].size;

    mprintf("loading ramdisk #%d (%s) to 0x%x ... ",
	    index, ramdiskheader->entry[index].name, initrd_start);

    file_pos = u_ramdiskheader + sizeof (*ramdiskheader);	/* actual position */

    /* Flush caches before loading. */
    flush_all_caches();

    memaddr = initrd_start;

    /* Skip to selected ramdisk.  */
    bd_seek(file_pos);
    /* Flush caches before loading again. */
    bd_read(memaddr, initrd_end - initrd_start);

    /* Flush caches after loading. */
    flush_all_caches();

    mprintf("finished.\n\n");
}
#endif

#if 0
/*  If the user entered initrd=anyname, then load this ramdisk ... 
   NB: if there is a '/' in anyname, then the ramdisk should be loaded by linux-kernel !
 */
void check_for_loadable_initrd()
{
    int i, ramdisk_no = -1;
    char *cmdl, *wantedname, *p;

    if (!ramdiskheader->no_entries)	/* any ramdisks available ? */
	return;

    cmdl = &commandline[0];
    while (*cmdl)
    {
	p = my_strcmp(cmdl, "initrd=", '=');
	if (p)
	{

	    /* search the name in the ramdisk_header... */
	    wantedname = &cmdl[7];
	    for (i = 0; i < ramdiskheader->no_entries; i++)
	    {
		p = my_strcmp(wantedname, ramdiskheader->entry[i].name, ' ');
		if (p)
		{
		    ramdisk_no = i;
		    i = MAX_RAMDISKS;
		    my_strcpy(cmdl, p);		/* remove the string !! */
		};
	    };

	    /* or maybe the user entered a number ? */
	    if ((ramdisk_no < 0) && (*wantedname >= '0') && (*wantedname <= '9'))
	    {
		ramdisk_no = (*wantedname - ((int)'0'));
		wantedname++;
		if ((*wantedname >= '0') && (*wantedname <= '9'))
		{
		    ramdisk_no *= 10;
		    ramdisk_no += (*wantedname - ((int)'0'));
		    wantedname++;
		}
		my_strcpy(cmdl, wantedname);	/* remove the string !! */
	    };

	    /* should we now load the ramdisk ? */
	    if (ramdisk_no >= 0)
	    {
		load_ramdisk(ramdisk_no);
		return;
	    };
	    cmdl += 7;
	} else
	{
	    cmdl++;
	};
    };				/* of while() */
}
#endif

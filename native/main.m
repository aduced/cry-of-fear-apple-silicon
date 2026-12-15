#import <Cocoa/Cocoa.h>
#import <mach-o/dyld.h>
#import <sys/sysctl.h>
#import <dlfcn.h>
#import <unistd.h>
#import <fcntl.h>
#import <errno.h>
#import <stdio.h>
#import <sys/stat.h>

#if !defined(__arm64__)
#error The launcher must be built for native Apple Silicon
#endif

static NSString *join(NSString *p, NSString *part) { return [p stringByAppendingPathComponent:part]; }
static int fail(NSString *message) {
    fprintf(stderr, "%s\n", message.UTF8String);
    if (!getenv("COF_TEST_ROOT")) {
        [NSApplication sharedApplication];
        NSAlert *alert = [NSAlert new];
        alert.messageText = @"Cry of Fear couldn’t start";
        alert.informativeText = message;
        [alert runModal];
    }
    return 1;
}

static BOOL valid(NSString *base) {
    if (!base.length) return NO;
    NSFileManager *fm = NSFileManager.defaultManager;
    for (NSString *name in @[@"maps/c_intro.bsp", @"maps/c_apartment1.bsp", @"liblist.gam", @"gfx.wad", @"config.cfg", @"media/menu.mp3"]) {
        if (![fm isReadableFileAtPath:join(join(base,@"cryoffear"),name)]) return NO;
    }
    return YES;
}

static NSString *findData(NSString *resources, NSString *support, NSString *home) {
    NSString *steam = join(support, @"Steam");
    NSString *depot = @"steamapps/content/app_223710/depot_223711";
    NSString *adjacent = NSBundle.mainBundle.bundlePath.stringByDeletingLastPathComponent;
    NSString *record = join(home, @"SteamLocation.txt");
    NSString *custom = [NSString stringWithContentsOfFile:record encoding:NSUTF8StringEncoding error:NULL];
    NSString *qa = getenv("COF_TEST_ROOT") && getenv("COF_TEST_DATA") ? [NSString stringWithUTF8String:getenv("COF_TEST_DATA")] : nil;
    NSArray<NSString *> *locations = @[resources, qa ?: @"", custom ?: @"",
        join(steam, @"steamapps/common/Cry of Fear"), join(steam, depot),
        join(join(steam, @"Steam.AppBundle/Steam/Contents/MacOS"), depot),
        join(adjacent, @"Cry of Fear")];
    BOOL downloading = NO;
    NSString *command = @"download_depot 223710 223711";
    NSURL *console = [NSURL URLWithString:@"steam://open/console"];
    for (;;) {
        for (NSString *path in locations)
            if (valid(path)) return path;
        if (getenv("COF_TEST_ROOT")) return nil;
        [NSApplication sharedApplication];
        NSAlert *alert = [NSAlert new];
        alert.messageText = downloading ? @"Finish the Steam download" : @"Get the original game files";
        alert.informativeText = downloading
            ? @"Paste the copied command into Steam’s Console and press Return. Wait for “Depot download complete”, then click Check Again. If needed, choose the depot_223711 folder shown by Steam."
            : @"Add Cry of Fear to your Steam library for free, then use Steam’s Console to download the game files. The button below copies this command to your clipboard and opens the console.\n\ndownload_depot 223710 223711\n\nAlready have the files? Choose their folder.";
        [alert addButtonWithTitle:downloading ? @"Check Again" : @"Copy Command & Open Steam"];
        [alert addButtonWithTitle:@"Choose Folder…"];
        [alert addButtonWithTitle:@"Quit"];
        NSModalResponse result = alert.runModal;
        if (result == NSAlertFirstButtonReturn) {
            if (downloading) continue;
            NSPasteboard *pasteboard = NSPasteboard.generalPasteboard;
            [pasteboard clearContents];
            [pasteboard setString:command forType:NSPasteboardTypeString];
            downloading = [NSWorkspace.sharedWorkspace openURL:console];
            if (!downloading) {
                NSAlert *missing = [NSAlert new];
                missing.messageText = @"Steam couldn’t open";
                missing.informativeText = @"Install Steam for Mac and sign in, or choose a folder from an existing Steam installation.";
                [missing runModal];
            }
            continue;
        }
        if (result != NSAlertSecondButtonReturn) return nil;
        NSOpenPanel *panel = [NSOpenPanel openPanel];
        panel.canChooseDirectories = YES;
        panel.canChooseFiles = NO;
        panel.prompt = @"Use Folder";
        panel.message = @"Choose depot_223711, the Cry of Fear installation folder, or its cryoffear subfolder.";
        while (panel.runModal == NSModalResponseOK) {
            NSString *path = panel.URL.path;
            if ([path.lastPathComponent.lowercaseString isEqual:@"cryoffear"])
                path = path.stringByDeletingLastPathComponent;
            if (valid(path)) {
                [path writeToFile:record atomically:YES encoding:NSUTF8StringEncoding error:NULL];
                return path;
            }
            panel.message = @"Some game files are missing. Wait for Steam to finish, then select the folder containing cryoffear/maps/c_intro.bsp.";
        }
    }
}

static BOOL prepareUnlocks(NSString *home, NSString *data) {
    NSString *relative = @"cryoffear/scriptsettings.dat";
    NSString *path = join(home, relative);
    struct stat info;
    if (lstat(path.fileSystemRepresentation, &info) == 0)
        return S_ISREG(info.st_mode) && access(path.fileSystemRepresentation, R_OK) == 0;
    if (errno != ENOENT) return NO;

    NSData *seed = [NSData dataWithContentsOfFile:join(data, relative)];
    if (!seed.length) return NO;
    NSString *temp = [path stringByAppendingFormat:@".%@", NSUUID.UUID.UUIDString];
    if (![seed writeToFile:temp options:NSDataWritingWithoutOverwriting error:NULL]) return NO;
    if (renamex_np(temp.fileSystemRepresentation, path.fileSystemRepresentation, RENAME_EXCL) == 0)
        return YES;
    int error = errno;
    unlink(temp.fileSystemRepresentation);
    return error == EEXIST && lstat(path.fileSystemRepresentation, &info) == 0 && S_ISREG(info.st_mode);
}

static void *module(NSString *dir, NSString *file, const char *sym) {
    void *handle = dlopen(join(dir,file).fileSystemRepresentation, RTLD_NOW|RTLD_LOCAL);
    void *api = handle ? dlsym(handle,sym) : NULL;
    if (!api) fprintf(stderr,"[load] %s: %s\n", file.UTF8String, dlerror());
    else fprintf(stderr,"[load] arm64 %s → %s\n", file.UTF8String, sym);
    return api;
}

int main(int argc, char **argv) {
    @autoreleasepool {
        NSBundle *bundle = NSBundle.mainBundle;
        NSString *libs = bundle.privateFrameworksPath;
        NSString *res = bundle.resourcePath;
        NSString *support = [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES) firstObject];
        NSString *legacy = join(bundle.bundlePath.stringByDeletingLastPathComponent, @"Cry of Fear Data");
        NSString *home = [NSFileManager.defaultManager fileExistsAtPath:legacy]
            ? legacy : join(support, @"Cry of Fear");
        BOOL testing = getenv("COF_TEST_ROOT") != NULL;
        if (testing) home = [NSString stringWithUTF8String:getenv("COF_TEST_ROOT")];
        BOOL verify = argc == 2 && !strcmp(argv[1],"--verify");
        NSFileManager *fm = NSFileManager.defaultManager;
        for (NSString *path in @[@"cryoffear/save", @"cryoffear/maps/graphs", @"cryoffear/sound/ambience", @"cryoffear/custom/sound", @"Logs"]) {
            NSError *error = nil;
            if (![fm createDirectoryAtPath:join(home,path) withIntermediateDirectories:YES attributes:nil error:&error])
                return fail(error.localizedDescription);
        }
        if (!verify) {
            NSString *log = join(home,@"Logs/Latest.log");
            if ([fm fileExistsAtPath:log]) rename(log.fileSystemRepresentation,join(home,@"Logs/Previous.log").fileSystemRepresentation);
            int fd = open(log.fileSystemRepresentation, O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW, 0600);
            if (fd >= 0) { dup2(fd,1); dup2(fd,2); close(fd); }
            setvbuf(stdout, NULL, _IOLBF, 0);
        }
        int translated = 0;
        size_t len = sizeof translated;
        int result = sysctlbyname("sysctl.proc_translated", &translated, &len, NULL, 0);
        fprintf(stderr,"[native] arm64 pointer=%zu translated=%d query=%d pid=%d\n", sizeof(void*)*8,translated,result,getpid());
        if (translated) return fail(@"Please open the native arm64 build.");
        typedef int (*Start)(int,char**,const char*,int,void(*)(const char*));
        Start start = module(libs,@"libxash.dylib","Host_Main");
        if (!start) return fail(@"The engine library or SDL framework is missing. Check Logs/Latest.log in your Cry of Fear profile.");
        if (verify) {
            for (NSArray *m in @[@[@"filesystem_stdio.dylib",@"GetFSAPI"], @[@"libref_gl.dylib",@"GetRefAPI"], @[@"libmenu.dylib",@"GetMenuAPI"], @[@"client_arm64.dylib",@"Initialize"], @[@"hl_arm64.dylib",@"GetEntityAPI2"], @[@"SDL2.framework/SDL2",@"SDL_Init"]])
                if (!module(libs,m[0],[m[1] UTF8String])) return 2;
        }
        NSString *data = findData(res,support,home);
        if (!data) return testing || verify ? 3 : 0;
        fprintf(stderr, "[native] Steam game data located. %s\n", [data isEqual:res]?"Internal":"External");
        if (verify) return 0;
        if (!prepareUnlocks(home, data))
            return fail(@"Couldn’t initialize unlocks. Check that the Steam installation contains cryoffear/scriptsettings.dat and the Cry of Fear profile is writable.");
        if (chdir(home.fileSystemRepresentation)) return fail(@"The settings folder is not accessible.");
        setenv("XASH3D_BASEDIR",home.fileSystemRepresentation,1);
        setenv("XASH3D_RODIR",data.fileSystemRepresentation,1);
        setenv("XASH3D_EXTRAS_PAK1",join(res,@"extras.pk3").fileSystemRepresentation,1);
        setenv("XASH3D_CRASH_DIR",join(home,@"Logs").fileSystemRepresentation,1);
        setenv("COF_NATIVE_BUNDLE","1",1);
        setenv("SDL_VIDEO_HIGHDPI_DISABLED","0",1);
        setenv("SDL_APP_NAME","Cry of Fear",1);
        char *defaults[] = {"-game","cryoffear","-dll","hl_arm64.dylib","-clientlib","client_arm64.dylib","-menulib","libmenu.dylib","-noip","-noip6"};
        int n=0;
        char **args = calloc(argc + 24,sizeof(char*));
        args[n++]=argv[0];
        for (size_t i=0;i<sizeof(defaults)/sizeof(defaults[0]);i++) args[n++]=defaults[i];
        for(int i=1;i<argc;i++) if(strncmp(argv[i],"-psn_",5)) args[n++]=argv[i];
        int rc = start(n,args,"cryoffear",0,NULL);
        fprintf(stderr,"[native] Host_Main exited with %d\n", rc);
        free(args);
        return rc;
    }
}

@interface NSObject (BrowUpdater)
- (instancetype)initWithStartingUpdater:(BOOL)start updaterDelegate:(id)updaterDelegate userDriverDelegate:(id)userDriverDelegate;
- (void)checkForUpdates:(id)sender;
@end

static id updater;

static BOOL runsFromDownload(void) {
    NSString *bundle = NSBundle.mainBundle.bundlePath;
    if (![bundle.pathExtension isEqualToString:@"app"]) return NO;
    NSString *downloads = NSSearchPathForDirectoriesInDomains(NSDownloadsDirectory, NSUserDomainMask, YES).firstObject;
    NSNumber *readOnly;
    [[NSURL fileURLWithPath:bundle] getResourceValue:&readOnly forKey:NSURLVolumeIsReadOnlyKey error:nil];
    return readOnly.boolValue || [bundle containsString:@"/AppTranslocation/"] ||
           (downloads && [bundle hasPrefix:[downloads stringByAppendingString:@"/"]]);
}
static void installFailed(NSString *reason) {
    NSAlert *alert = [NSAlert new];
    alert.messageText = @"Brow could not install itself";
    alert.informativeText = [reason stringByAppendingString:@"\n\nBrow continues from its current location. You can also drag Brow to a folder yourself."];
    [alert runModal];
}
static void offerInstall(void) {
    if (!runsFromDownload()) return;
    [NSApp activateIgnoringOtherApps:YES];
    NSAlert *offer = [NSAlert new];
    offer.messageText = @"Install Brow in your Applications folder?";
    offer.informativeText = @"Brow copies itself to the Applications folder in your home folder, then opens from there. Brow can keep itself up to date only after you install it.";
    [offer addButtonWithTitle:@"Install"];
    [offer addButtonWithTitle:@"Not Now"];
    if ([offer runModal] != NSAlertFirstButtonReturn) return;
    NSFileManager *files = NSFileManager.defaultManager;
    NSURL *source = NSBundle.mainBundle.bundleURL;
    NSURL *folder = [files.homeDirectoryForCurrentUser URLByAppendingPathComponent:@"Applications" isDirectory:YES];
    NSURL *target = [folder URLByAppendingPathComponent:@"Brow.app" isDirectory:YES];
    for (NSRunningApplication *other in NSWorkspace.sharedWorkspace.runningApplications)
        if (![other isEqual:NSRunningApplication.currentApplication] &&
            [other.bundleURL.URLByStandardizingPath.path isEqualToString:target.URLByStandardizingPath.path])
            return installFailed(@"The installed Brow is open. Quit it, then open this copy again.");
    NSError *error;
    NSURL *staging;
    if ([files createDirectoryAtURL:folder withIntermediateDirectories:YES attributes:nil error:&error])
        staging = [files URLForDirectory:NSItemReplacementDirectory inDomain:NSUserDomainMask appropriateForURL:folder create:YES error:&error];
    NSURL *staged = [staging URLByAppendingPathComponent:@"Brow.app" isDirectory:YES];
    BOOL done = staging && [files copyItemAtURL:source toURL:staged error:&error];
    if (done) {
        if ([files fileExistsAtPath:target.path]) done = [files trashItemAtURL:target resultingItemURL:nil error:&error];
        done = done && [files moveItemAtURL:staged toURL:target error:&error];
    }
    if (staging) [files removeItemAtURL:staging error:nil];
    if (!done) return installFailed(error.localizedDescription ?: @"The copy did not complete.");
    NSURL *volume;
    [source getResourceValue:&volume forKey:NSURLVolumeURLKey error:nil];
    BOOL image = [source.path hasPrefix:@"/Volumes/"] && volume;
    NSTask *reopen = [NSTask new];
    reopen.executableURL = [NSURL fileURLWithPath:@"/bin/sh"];
    NSString *script = @"while kill -0 \"$1\" 2>/dev/null; do sleep 0.1; done; "
                       @"xattr -dr com.apple.quarantine \"$2\"; open \"$2\"; "
                       @"if [ -n \"$3\" ]; then hdiutil detach \"$3\" -quiet; fi";
    reopen.arguments = @[@"-c", script, @"sh", @(NSProcessInfo.processInfo.processIdentifier).stringValue, target.path,
                         image ? volume.path : @""];
    if (![reopen launchAndReturnError:&error]) return installFailed(error.localizedDescription);
    exit(0);
}
static void startUpdater(void) {
    if (!NSBundle.mainBundle.infoDictionary[@"SUFeedURL"] || runsFromDownload()) return;
    NSString *path = [NSBundle.mainBundle.privateFrameworksPath stringByAppendingPathComponent:@"Sparkle.framework"];
    if (![[NSBundle bundleWithPath:path] load]) return;
    updater = [[NSClassFromString(@"SPUStandardUpdaterController") alloc] initWithStartingUpdater:YES
                                                                                   updaterDelegate:nil
                                                                                userDriverDelegate:nil];
}

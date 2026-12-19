// SPDX-License-Identifier: GPL-3.0-or-later
#import <Foundation/Foundation.h>

// File Provider may expose a normal-looking path before its bytes are local.
// Avoid opening a placeholder synchronously on the operator's thread.
bool stationRequestDownload(const char* path, bool placeholder) {
    @autoreleasepool {
        NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
        NSString* status = nil;
        if (!placeholder && (![url getResourceValue:&status forKey:NSURLUbiquitousItemDownloadingStatusKey error:nullptr]
            || ![status isEqualToString:NSURLUbiquitousItemDownloadingStatusNotDownloaded])) return false;
        [[NSFileManager defaultManager] startDownloadingUbiquitousItemAtURL:url error:nullptr];
        return true;
    }
}

double stationAddedTime(const char* path) {
    @autoreleasepool {
        NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
        NSDate* added = nil;
        [url getResourceValue:&added forKey:NSURLAddedToDirectoryDateKey error:nullptr];
        return [added timeIntervalSince1970];
    }
}

#import <Foundation/Foundation.h>
#import <UserNotifications/UserNotifications.h>

// Request alert permission only after opt-in. Command-line builds may run
// outside an application bundle, where the system cannot deliver alerts.
void eg_alert(const char *s, size_t n, const char *artist, size_t len) {
    if (!NSBundle.mainBundle.bundleIdentifier) return;
    UNMutableNotificationContent *content = [UNMutableNotificationContent new];
    content.title = [[NSString alloc] initWithBytes:s length:n encoding:NSUTF8StringEncoding] ?: @"Eargasm";
    content.body = [[NSString alloc] initWithBytes:artist length:len encoding:NSUTF8StringEncoding] ?: @"";
    UNUserNotificationCenter *center = UNUserNotificationCenter.currentNotificationCenter;
    [center requestAuthorizationWithOptions:UNAuthorizationOptionAlert completionHandler:^(BOOL granted, NSError *error) {
        if (!granted || error) return;
        UNNotificationRequest *request = [UNNotificationRequest requestWithIdentifier:@"playing" content:content trigger:nil];
        [center addNotificationRequest:request withCompletionHandler:nil];
    }];
}

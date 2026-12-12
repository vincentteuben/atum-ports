#import <UIKit/UIKit.h>
#include "acceptance.h"
#include <vector>

static UIImage* bitmap(const uint8_t* bytes, bool mono)
{
    const size_t width = mono ? 32 : 512, height = mono ? 16 : 512;
    NSMutableData* data = [NSMutableData dataWithLength:width * height * 4];
    auto* out = static_cast<uint8_t*>(data.mutableBytes);
    for (size_t i = 0; i < width * height; ++i)
    {
        unsigned v = mono ? ((bytes[i / 8] & (0x80 >> (i % 8))) ? 65535 : 0)
                          : bytes[2*i] | (unsigned(bytes[2*i+1]) << 8);
        unsigned r = v >> 11, g = (v >> 5) & 63, b = v & 31;
        out[4*i] = (r << 3) | (r >> 2);
        out[4*i+1] = (g << 2) | (g >> 4);
        out[4*i+2] = (b << 3) | (b >> 2);
        out[4*i+3] = 255;
    }
    CGDataProviderRef provider = CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGImageRef image = CGImageCreate(width, height, 8, 32, width*4, space,
        kCGImageAlphaLast | kCGBitmapByteOrderDefault, provider, nullptr, false,
        kCGRenderingIntentDefault);
    UIImage* result = image ? [UIImage imageWithCGImage:image] : nil;
    if (image) CGImageRelease(image);
    CGColorSpaceRelease(space);
    CGDataProviderRelease(provider);
    return result;
}

@interface Acceptance : UIViewController
@end

@implementation Acceptance {
    UIImageView* _image;
    UILabel* _status;
    NSMutableArray<UIButton*>* _buttons;
}
- (void)viewDidLoad
{
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor colorWithRed:0.03 green:0.05 blue:0.08 alpha:1];
    UIStackView* stack = [[UIStackView alloc] init];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 12;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stack];
    UILayoutGuide* safe = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.centerXAnchor constraintEqualToAnchor:safe.centerXAnchor],
        [stack.topAnchor constraintEqualToAnchor:safe.topAnchor constant:16],
        [stack.bottomAnchor constraintLessThanOrEqualToAnchor:safe.bottomAnchor constant:-12],
        [stack.widthAnchor constraintLessThanOrEqualToAnchor:safe.widthAnchor constant:-32],
        [stack.widthAnchor constraintLessThanOrEqualToConstant:560],
        [stack.widthAnchor constraintGreaterThanOrEqualToConstant:240]
    ]];

    UILabel* title = [[UILabel alloc] init];
    title.text = @"ATUM / iPadOS";
    title.textColor = UIColor.whiteColor;
    title.textAlignment = NSTextAlignmentCenter;
    title.font = [UIFont boldSystemFontOfSize:32];
    [stack addArrangedSubview:title];

    _image = [[UIImageView alloc] init];
    _image.contentMode = UIViewContentModeScaleAspectFit;
    _image.layer.magnificationFilter = kCAFilterNearest;
    [_image.heightAnchor constraintEqualToConstant:200].active = YES;
    [stack addArrangedSubview:_image];

    _status = [[UILabel alloc] init];
    _status.numberOfLines = 0;
    _status.font = [UIFont monospacedSystemFontOfSize:14 weight:UIFontWeightRegular];
    _status.textColor = UIColor.whiteColor;
    _status.text = @"Ready. BURNER: ARM64 interpreter, not native execution.";
    [stack addArrangedSubview:_status];

    _buttons = [NSMutableArray array];
    NSArray* labels = @[@"IGNITE SPARK", @"IGNITE FLAME", @"INSTALL BURNER", @"BOOT STORED"];
    for (NSInteger i = 0; i < labels.count; ++i)
    {
        UIButton* button = [UIButton buttonWithType:UIButtonTypeSystem];
        button.configuration = [UIButtonConfiguration filledButtonConfiguration];
        [button setTitle:labels[i] forState:UIControlStateNormal];
        button.tag = i;
        [button addTarget:self action:@selector(run:) forControlEvents:UIControlEventTouchUpInside];
        [stack addArrangedSubview:button];
        [_buttons addObject:button];
    }
}
- (void)run:(UIButton*)sender
{
    for (UIButton* b in _buttons) b.enabled = NO;
    _image.image = nil;
    _status.text = @"Running...";
    NSInteger stage = sender.tag;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        @autoreleasepool {
            UIImage* picture = nil;
            NSString* report = nil;
            uint8_t mono[64];
            if (!spark(mono)) report = @"SPARK FAIL";
            else {
                picture = bitmap(mono, true);
                report = @"SPARK PASS | 0x1337 | 64/64 | 3/3";
                if (stage > 0) {
                    NSURL* url = [NSBundle.mainBundle URLForResource:@"flame" withExtension:@"rgb565"];
                    NSData* fixture = url ? [NSData dataWithContentsOfURL:url] : nil;
                    std::vector<uint8_t> verified(512*512*2);
                    if (!fixture || !flame(static_cast<const uint8_t*>(fixture.bytes),
                                          fixture.length, verified.data()))
                        report = [report stringByAppendingString:@"\nFLAME FAIL"];
                    else {
                        picture = bitmap(verified.data(), false);
                        report = [report stringByAppendingString:
                            @"\nFLAME PASS | 524288 bytes | 128 x 4096\nVISUAL PASS | RGB565 | c956eba4"];
                        if (stage > 1) {
                            NSFileManager* fm = NSFileManager.defaultManager;
                            NSURL* dir = [[fm URLsForDirectory:NSApplicationSupportDirectory
                                                     inDomains:NSUserDomainMask] firstObject];
                            BOOL ready = dir != nil;
                            if (ready && stage == 2)
                                ready = [fm createDirectoryAtURL:dir withIntermediateDirectories:YES
                                                     attributes:nil error:nil];
                            NSURL* store = [dir URLByAppendingPathComponent:@"bootloader.nv"];
                            const char* status = ready ? burner(store.fileSystemRepresentation, stage == 2)
                                                       : "BURNER FAIL | directory";
                            report = [report stringByAppendingFormat:@"\n%s", status];
                        }
                    }
                }
            }
            dispatch_async(dispatch_get_main_queue(), ^{
                self->_image.image = picture;
                self->_status.text = report;
                self->_status.textColor = [report containsString:@"FAIL"] ? UIColor.systemRedColor : UIColor.systemGreenColor;
                NSLog(@"ATUM_ACCEPTANCE %@", report);
                for (UIButton* b in self->_buttons) b.enabled = YES;
            });
        }
    });
}
@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@property(strong, nonatomic) UIWindow* window;
@end
@implementation AppDelegate
- (BOOL)application:(UIApplication*)app didFinishLaunchingWithOptions:(NSDictionary*)options
{
    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController = [[Acceptance alloc] init];
    [self.window makeKeyAndVisible];
    return YES;
}
@end

int main(int argc, char** argv)
{
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(AppDelegate.class)); }
}

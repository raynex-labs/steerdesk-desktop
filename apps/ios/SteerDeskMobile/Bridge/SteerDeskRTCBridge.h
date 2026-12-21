#import <CoreVideo/CoreVideo.h>
#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, SteerDeskSignalState) {
  SteerDeskSignalStateConnecting = 0,
  SteerDeskSignalStateConnected,
  SteerDeskSignalStateFailed,
  SteerDeskSignalStateClosed,
  SteerDeskSignalStateReconnecting,
  SteerDeskSignalStateServerClosed,
  SteerDeskSignalStateTLSCertificateError,
  SteerDeskSignalStateCredentialUnavailable,
  SteerDeskSignalStateServerRestarting,
};

typedef NS_ENUM(NSInteger, SteerDeskConnectionState) {
  SteerDeskConnectionStateConnecting = 0,
  SteerDeskConnectionStateConnected,
  SteerDeskConnectionStateGathering,
  SteerDeskConnectionStateDisconnected,
  SteerDeskConnectionStateFailed,
  SteerDeskConnectionStateClosed,
  SteerDeskConnectionStateIncorrectPassword,
  SteerDeskConnectionStateNoSuchID,
  SteerDeskConnectionStateRemoteUnavailable,
  SteerDeskConnectionStateProxyRelayUnavailable,
};

typedef NS_ENUM(NSInteger, SteerDeskPointerAction) {
  SteerDeskPointerActionMove = 0,
  SteerDeskPointerActionLeftDown,
  SteerDeskPointerActionLeftUp,
  SteerDeskPointerActionRightDown,
  SteerDeskPointerActionRightUp,
  SteerDeskPointerActionMiddleDown,
  SteerDeskPointerActionMiddleUp,
};

typedef NS_ENUM(NSInteger, SteerDeskVideoAdaptationPolicy) {
  SteerDeskVideoAdaptationPolicyFrameRatePriority = 0,
  SteerDeskVideoAdaptationPolicyQualityPriority,
  SteerDeskVideoAdaptationPolicyBalanced,
};

@class SteerDeskRTCBridge;
@class UIImage;

typedef NS_ENUM(NSInteger, SteerDeskTraversalMode) {
  SteerDeskTraversalModeUnknown = 0,
  SteerDeskTraversalModeDirect,
  SteerDeskTraversalModeRelay,
};

typedef struct {
  uint32_t inboundBitrate;
  uint32_t outboundBitrate;
  float lossRate;
} SteerDeskTrafficStats;

/// Value snapshot: no MiniRTC callback-owned memory crosses the main queue.
typedef struct {
  SteerDeskTrafficStats video;
  SteerDeskTrafficStats audio;
  SteerDeskTrafficStats data;
  SteerDeskTrafficStats total;
  double rttMilliseconds;
  BOOL srtpActive;
  SteerDeskTraversalMode traversalMode;
  char relayProtocol[8];
} SteerDeskNetworkStats;

@protocol SteerDeskRTCBridgeDelegate <NSObject>
@optional
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didChangeSignalState:(SteerDeskSignalState)state;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didChangeIdentityStorageError:(BOOL)hasError;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    joinDelivery:(NSString *)status remoteID:(NSString *)remoteID;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didChangeConnectionState:(SteerDeskConnectionState)state
                    remoteID:(NSString *)remoteID
                      detail:(NSString *)detail
    NS_SWIFT_NAME(rtcBridge(_:didChange:remoteID:detail:));
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didProvisionIdentity:(NSString *)identity;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceivePixelBuffer:(CVPixelBufferRef)pixelBuffer
                    width:(NSInteger)width
                   height:(NSInteger)height
            captureUptime:(NSTimeInterval)captureUptime;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceiveHostName:(NSString *)hostName
            appVersion:(NSString *)appVersion
              platform:(NSString *)platform
          displayNames:(NSArray<NSString *> *)displayNames
          displaySizes:(NSArray<NSValue *> *)displaySizes
 supportsVideoSettings:(BOOL)supportsVideoSettings
 supportsHighFrameRate:(BOOL)supportsHighFrameRate
     supportsTextInput:(BOOL)supportsTextInput
 supportsRelativeMouse:(BOOL)supportsRelativeMouse
   supportsNativeTouch:(BOOL)supportsNativeTouch
     supportsNativePen:(BOOL)supportsNativePen
    supportsMicrophone:(BOOL)supportsMicrophone
      lockOnDisconnect:(nullable NSNumber *)lockOnDisconnect
 otherControllersConnected:(BOOL)otherControllersConnected;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge windowsUnlock:(NSString *)state
           target:(NSString *)target allowBlank:(BOOL)allowBlank;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge disconnectLockResult:(uint32_t)requestID accepted:(BOOL)accepted;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge microphoneRequest:(uint32_t)request
          sharing:(BOOL)sharing error:(NSString *)error;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceiveVideoSettingsQuality:(NSInteger)quality
                        frameRate:(NSInteger)frameRate
                       preference:(NSInteger)preference
                        requestID:(uint32_t)requestID
                         accepted:(BOOL)accepted;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceivePresence:(NSDictionary<NSString *, NSNumber *> *)presence
               snapshot:(BOOL)snapshot;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceiveDisplayResolutions:(NSData *)message;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didFailDisplayResolutionRequest:(uint32_t)requestID;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceiveAnnouncementMessage:(NSData *)message;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didFailAnnouncementRequest:(NSString *)requestID;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
      didReceiveCursorShape:(NSInteger)shape
                     bitmap:(nullable UIImage *)bitmap
                    hotspot:(CGPoint)hotspot
             positionUpdate:(BOOL)positionUpdate
              positionValid:(BOOL)positionValid
                          x:(float)x
                          y:(float)y
              visualOffsetX:(float)visualOffsetX
              visualOffsetY:(float)visualOffsetY
               displayIndex:(NSInteger)displayIndex;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceiveClipboardText:(NSString *)text;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceiveServiceAvailable:(BOOL)available
              interactiveStage:(NSString *)stage;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didSendSecureAttention:(BOOL)success;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceivePrivacyStatus:(NSData *)data;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didSendPrivacyRequest:(uint32_t)requestID success:(BOOL)success;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didReceiveFileBrowser:(NSData *)event;
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didUpdateFile:(uint32_t)fileID
             name:(NSString *)name
         progress:(double)progress
          sending:(BOOL)sending
     completedURL:(nullable NSURL *)completedURL
    NS_SWIFT_NAME(rtcBridge(_:didUpdateFile:name:progress:sending:completedURL:));
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didUpdateNetworkStats:(SteerDeskNetworkStats)stats
             localDecoder:(NSString *)decoder
            localEndpoint:(NSString *)localEndpoint
           remoteEndpoint:(NSString *)remoteEndpoint
    NS_SWIFT_NAME(rtcBridge(_:didUpdateNetworkStats:localDecoder:localEndpoint:remoteEndpoint:));
- (void)rtcBridge:(SteerDeskRTCBridge *)bridge
    didUpdateRemoteVideoEncoder:(NSString *)encoder captureMethod:(NSString *)captureMethod;
@end

/// Objective-C++ boundary around the native MiniRTC C API.
///
/// All MiniRTC ownership and calls are serialized internally. Delegate methods
/// are delivered on the main queue so SwiftUI never touches callback threads.
@interface SteerDeskRTCBridge : NSObject
- (instancetype)init NS_UNAVAILABLE;
/// Delivers owned PCM on the player's serial queue, independently of UI delegates.
- (instancetype)initWithAudioQueue:(dispatch_queue_t)queue
                      audioHandler:(void (^)(NSData *pcm, NSTimeInterval receivedAt))handler;
@property(nonatomic) BOOL viewOnly;
@property(atomic) BOOL windowsUnlockPending;
+ (NSString *)gameLayout:(NSString *)request NS_SWIFT_NAME(gameLayout(_:));
+ (NSString *)diagnosticReport:(NSString *)host port:(NSInteger)port lastFailure:(BOOL)failure
    NS_SWIFT_NAME(diagnosticReport(_:port:lastFailure:));
+ (NSString *)historyEndpoint:(NSString *)host port:(NSInteger)port NS_SWIFT_NAME(historyEndpoint(_:port:));
+ (BOOL)isDomainEndpoint:(NSString *)input NS_SWIFT_NAME(isDomainEndpoint(_:));
+ (nullable NSString *)normalizedProxy:(NSString *)input full:(BOOL)full NS_SWIFT_NAME(normalizedProxy(_:full:));
+ (nullable NSString *)directEndpoint:(NSString *)input NS_SWIFT_NAME(directEndpoint(_:));
+ (nullable NSDictionary<NSString *, NSString *> *)deviceTrustInfoForDeviceID:(NSString *)deviceID;

@property(nonatomic, weak, nullable) id<SteerDeskRTCBridgeDelegate> delegate;

- (void)configureWithSignalHost:(NSString *)host
                     signalPort:(NSInteger)signalPort
                          proxy:(NSString *)proxy full:(BOOL)full;
- (void)setVideoAdaptationPolicy:(SteerDeskVideoAdaptationPolicy)policy;
- (void)sendVideoSettingsWithQuality:(NSInteger)quality
                          frameRate:(NSInteger)frameRate
                         preference:(NSInteger)preference
                          requestID:(uint32_t)requestID
    NS_SWIFT_NAME(sendVideoSettings(quality:frameRate:preference:requestID:));
- (void)requestDisconnectLock:(uint32_t)requestID;
- (void)sendDisplayResolution:(NSInteger)displayID
                  displayKey:(NSString *)displayKey
                       width:(NSInteger)width
                      height:(NSInteger)height
                   requestID:(uint32_t)requestID
    NS_SWIFT_NAME(sendDisplayResolution(displayID:displayKey:width:height:requestID:));
- (void)requestPresenceForRemoteIDs:(NSArray<NSString *> *)remoteIDs
                         subscribe:(BOOL)subscribe
    NS_SWIFT_NAME(requestPresence(remoteIDs:subscribe:));
- (void)invalidatePresence;
- (void)sendAnnouncementRequest:(NSData *)request requestID:(NSString *)requestID
    NS_SWIFT_NAME(sendAnnouncementRequest(_:requestID:));

- (void)connectToRemoteID:(NSString *)remoteID
                 password:(NSString *)password
              expectedKey:(NSString *)expectedKey
                    saved:(BOOL)saved
            windowsUnlock:(BOOL)windowsUnlock
               forceRelay:(BOOL)forceRelay
       displayResolutions:(NSData *)displayResolutions;
- (void)submitWindowsUnlock:(NSString *)target password:(NSString *)password blank:(BOOL)blank
                 completion:(void (^)(BOOL))completion;
- (void)disconnect;
- (void)verifySignalingAfterBackground:(BOOL)afterBackground
    NS_SWIFT_NAME(verifySignaling(afterBackground:));
// Close both session and signaling peers, including automatic reconnection.
- (void)stopNetworking;
- (void)requestKeyFrame;

- (void)gameControl:(NSInteger)control x:(float)x y:(float)y binding:(NSInteger)binding
           pointerX:(float)pointerX pointerY:(float)pointerY
    NS_SWIFT_NAME(gameControl(_:x:y:binding:pointerX:pointerY:));
- (void)sendTouchContacts:(NSArray<NSArray<NSNumber *> *> *)contacts display:(NSInteger)display
    NS_SWIFT_NAME(sendTouch(contacts:display:));
- (void)sendPointerAtX:(float)x
                     y:(float)y
                action:(SteerDeskPointerAction)action
    NS_SWIFT_NAME(sendPointer(x:y:action:));
- (void)sendScrollX:(float)x y:(float)y deltaX:(NSInteger)deltaX
              deltaY:(NSInteger)deltaY;
- (void)sendWindowsKeyCode:(NSUInteger)keyCode isDown:(BOOL)isDown;
- (void)sendKeyChord:(NSUInteger)keyCode modifiers:(NSArray<NSNumber *> *)modifiers;
- (void)sendText:(NSString *)text;
- (void)sendCommittedText:(NSString *)text;
- (void)switchToDisplay:(NSInteger)displayIndex;
+ (BOOL)activatePlaybackAudio;
- (void)setMicrophoneRequest:(uint32_t)request windows:(BOOL)windows;
- (void)setAudioEnabled:(BOOL)enabled;
- (void)sendClipboardText:(NSString *)text completion:(void (^)(BOOL success))completion;
- (void)browseFiles:(NSData *)request NS_SWIFT_NAME(browseFiles(_:));
- (uint32_t)sendFileAtURL:(NSURL *)fileURL NS_SWIFT_NAME(sendFile(at:));
- (void)sendSecureAttentionSequence;
- (void)sendPrivacyCommand:(BOOL)enable
                      lock:(BOOL)lock
           blockLocalInput:(BOOL)blockLocalInput
                 requestID:(uint32_t)requestID;

@end

NS_ASSUME_NONNULL_END

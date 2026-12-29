"""Generate an isolated simulator app and UI test target using only Xcode and Python."""
from pathlib import Path
import plistlib
import sys

sources, destination = map(Path, sys.argv[1:])
tests = Path(__file__).resolve().parent
project = destination / 'Split.xcodeproj'
schemes = project / 'xcshareddata/xcschemes'
schemes.mkdir(parents=True, exist_ok=True)
objects = {}

def obj(isa, **fields):
    key = f'{len(objects)+1:024X}'
    objects[key] = dict(isa=isa, **fields)
    return key

def config(**settings):
    debug = obj('XCBuildConfiguration', name='Debug', buildSettings=settings)
    return obj('XCConfigurationList', buildConfigurations=[debug], defaultConfigurationName='Debug',
               defaultConfigurationIsVisible='0')

files, products = [], []
def target(name, paths, kind, ext, **settings):
    builds = []
    for path in paths:
        ref = obj('PBXFileReference', path=str(path.resolve()), sourceTree='<absolute>',
                  lastKnownFileType='sourcecode.c.objc')
        files.append(ref)
        builds.append(obj('PBXBuildFile', fileRef=ref))
    product = obj('PBXFileReference', path=name+ext, sourceTree='BUILT_PRODUCTS_DIR',
                  explicitFileType='wrapper.application' if ext == '.app' else 'wrapper.cfbundle')
    products.append(product)
    return obj('PBXNativeTarget', name=name, productName=name, productReference=product,
               productType='com.apple.product-type.'+kind, dependencies=[], buildRules=[],
               buildConfigurationList=config(PRODUCT_NAME=name,
                   PRODUCT_BUNDLE_IDENTIFIER='org.honggo.regression.'+name,
                   GENERATE_INFOPLIST_FILE='YES', **settings),
               buildPhases=[obj('PBXSourcesBuildPhase', files=builds, buildActionMask='2147483647',
                                runOnlyForDeploymentPostprocessing='0')])

app = target('Split', sorted(sources.glob('*.m'))+[tests/'Host.m'], 'application', '.app',
             HEADER_SEARCH_PATHS=[str(sources.resolve())],
             OTHER_LDFLAGS=' '.join('-framework '+name for name in
                'Foundation CoreFoundation UIKit CoreText PhotosUI ImageIO UniformTypeIdentifiers QuartzCore CoreGraphics Metal'.split()),
             INFOPLIST_KEY_UIApplicationSceneManifest_Generation='YES',
             INFOPLIST_KEY_UILaunchScreen_Generation='YES',
             INFOPLIST_KEY_UISupportedInterfaceOrientations_iPad='UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight')
ui = target('SplitUI', [tests/'Swipe.m'], 'bundle.ui-testing', '.xctest', TEST_TARGET_NAME='Split')
objects[ui]['dependencies'] = [obj('PBXTargetDependency', target=app)]
group = obj('PBXGroup', sourceTree='<group>', children=files+products)
root = obj('PBXProject', mainGroup=group, targets=[app, ui], projectDirPath='', projectRoot='',
           attributes={'TargetAttributes':{ui:{'TestTargetID':app}}},
           compatibilityVersion='Xcode 14.0', developmentRegion='en', knownRegions=['en','Base'],
           buildConfigurationList=config(SDKROOT='iphonesimulator', SUPPORTED_PLATFORMS='iphonesimulator',
               IPHONEOS_DEPLOYMENT_TARGET='26.0', TARGETED_DEVICE_FAMILY='2',
               CLANG_ENABLE_MODULES='YES', CLANG_ENABLE_OBJC_ARC='YES', ONLY_ACTIVE_ARCH='YES'))
(project/'project.pbxproj').write_bytes(plistlib.dumps(dict(archiveVersion='1', objectVersion='56',
    classes={}, objects=objects, rootObject=root),sort_keys=False))

def reference(key, name, ext):
    return (f'<BuildableReference BuildableIdentifier="primary" BlueprintIdentifier="{key}" '
            f'BuildableName="{name}{ext}" BlueprintName="{name}" ReferencedContainer="container:Split.xcodeproj"/>')

app_ref = reference(app,'Split','.app')
ui_ref = reference(ui,'SplitUI','.xctest')
(schemes/'Split.xcscheme').write_text(f"""<Scheme version="1.7">
<BuildAction buildImplicitDependencies="YES"><BuildActionEntries>
<BuildActionEntry buildForTesting="YES">{app_ref}</BuildActionEntry>
<BuildActionEntry buildForTesting="YES">{ui_ref}</BuildActionEntry>
</BuildActionEntries></BuildAction>
<TestAction buildConfiguration="Debug" selectedDebuggerIdentifier="Xcode.DebuggerFoundation.Debugger.LLDB"
 selectedLauncherIdentifier="Xcode.DebuggerFoundation.Launcher.LLDB" shouldUseLaunchSchemeArgsEnv="YES">
<Testables><TestableReference skipped="NO" parallelizable="NO">{ui_ref}</TestableReference></Testables>
<MacroExpansion>{app_ref}</MacroExpansion></TestAction>
</Scheme>""")

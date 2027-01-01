import bridge from 'libwinbridge.so';
@Entry
@Component
struct WinDroidHarmony {
  @State report: string = 'Run native compatibility check';
  build() {
    Column({space: 20}) {
      Text('WinDroid').fontSize(34).fontColor('#FFFFFF')
      Text('CRONCH Labs • HarmonyOS native research').fontColor('#9DB8D6').fontSize(15)
      Text('Windows guest is not yet bootable on this port.').fontColor('#FFFFFF')
      Button('Check native runtime').backgroundColor('#0078D4').onClick(() => { this.report = bridge.probe(); })
      Text(this.report).fontColor('#FFFFFF').fontSize(15)
    }.padding(24).height('100%').width('100%').backgroundColor('#000D1A')
  }
}

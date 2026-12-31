import hrk from 'libentry.so';

@Entry
@Component
struct Index {
  @State result: string = '正在检查时间轴';

  aboutToAppear(): void {
    try {
      const time = hrk.probeTimeline();
      this.result = time === 3000 ? `第 5 拍 · ${time} ms` : '时间轴校验失败';
    } catch {
      this.result = '时间轴调用失败';
    }
  }

  build() {
    Column({ space: 16 }) {
      Text('PFH').fontSize(42).fontWeight(FontWeight.Bold).fontColor('#FFFFFF')
      Text('HRK 时间轴').fontSize(18).fontColor('#B6C4D9')
      Text(this.result).fontSize(24).fontColor('#6EE7C6')
    }
    .width('100%')
    .height('100%')
    .justifyContent(FlexAlign.Center)
    .backgroundColor('#101928')
  }
}

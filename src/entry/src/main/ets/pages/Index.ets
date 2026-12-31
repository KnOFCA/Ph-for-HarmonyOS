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


  @State status: string = '就绪';
  @State mounted: boolean = true;
  @State diagnostic: boolean = false;
  @State level: number = 0;
  private session: number = 0;
  private request: number = 0;
  private timer: number = -1;

  private send(command: number): void {
    if (command >= 20 || command === 5) {
      this.session++;
    }
    const session = this.session;
    const request = ++this.request;
    setTimeout(() => {
      if (session === this.session && request === this.request) {
        this.status = hrk.tablet(command >= 20 ? command + this.level * 10 : command);
      }
    }, 0);
  }

  onPageShow(): void {
    this.timer = setInterval(() => {
      this.status = hrk.tablet(0);
    }, 16);
  }

  onPageHide(): void {
    this.request++;
    clearInterval(this.timer);
    hrk.tablet(3);
  }

  build() {
    Column({ space: 8 }) {
      Row({ space: 18 }) {
        Text(this.diagnostic ? 'PFH  /  M1' : this.level === 0 ? 'PFH  /  Tap 30' : this.level === 1 ? '双轨  /  普通' : '双轨  /  进阶').fontSize(22).fontWeight(FontWeight.Bold).fontColor('#FFFFFF')
        Text(this.result).fontSize(16).fontColor('#6EE7C6')
        Text(this.status).layoutWeight(1).maxLines(1).minFontSize(10).maxFontSize(16).fontColor('#FFFFFF')
      }
      if (this.mounted) {
        XComponent({ id: 'stage', type: XComponentType.SURFACE, libraryname: 'entry' })
          .width('100%').layoutWeight(1)
      } else {
        Blank().layoutWeight(1)
      }
      if (this.diagnostic) {
        Row({ space: 14 }) {
          Button('低时延 ×10').onClick(() => { this.status = hrk.tablet(1); })
          Button('普通 ×10').onClick(() => { this.status = hrk.tablet(2); })
          Button('暂停').onClick(() => { this.status = hrk.tablet(3); })
          Button('继续').onClick(() => { this.status = hrk.tablet(4); })
          Button('重建画面').onClick(() => {
            this.mounted = false;
            setTimeout(() => { this.mounted = true; }, 350);
          })
          Button('返回练习').onClick(() => { this.send(5); this.diagnostic = false; })
        }
        Row({ space: 12 }) {
          Text('故障注入').fontSize(14).fontColor('#B6C4D9')
          Button('停滞').onClick(() => { hrk.tablet(6); })
          Button('溢出').onClick(() => { hrk.tablet(7); })
          Button('迟到').onClick(() => { hrk.tablet(8); })
          Button('模拟换路').onClick(() => { hrk.tablet(9); })
          Button('取消触点').onClick(() => { hrk.tablet(10); })
        }
      } else {
        Row({ space: 12 }) {
            ForEach(['Tap 30', '双轨 · 普通', '双轨 · 进阶'], (label: string, index: number) => {
              Button(label).fontSize(15).height(36)
                .backgroundColor(this.level === index ? '#6EE7C6' : '#263950')
                .fontColor(this.level === index ? '#101928' : '#FFFFFF')
                .onClick(() => { this.level = index; })
            })
        }.enabled(this.status.startsWith('就绪')).height(36)
        Text(this.level === 0 ? '四拍预备  ·  色块到达横线时轻点  ·  左右同时出现时双指同押' : '四拍预备  ·  横条轻点  ·  菱形接住  ·  箭头快滑  ·  长条按住跟随圆靶  ·  双线同押')
          .fontSize(15).fontColor('#B6C4D9').height(24)
        Row({ space: 16 }) {
          if (this.status.startsWith('播放') || this.status.startsWith('暂停')) {
            Button(this.status.startsWith('播放') ? '暂停' : '继续')
              .onClick(() => { this.send(this.status.startsWith('播放') ? 3 : 4); })
          } else {
            Button(this.status.startsWith('就绪') ? '开始练习' : '重试')
              .backgroundColor('#6EE7C6').fontColor('#101928').onClick(() => { this.send(20); })
            Button('自动演奏').onClick(() => { this.send(21); })
            if (this.status.startsWith('结算')) {
              Button('回放').onClick(() => { this.send(22); })
            }
          }
          if (this.status.startsWith('就绪')) {
            Button('M1 诊断').onClick(() => { this.diagnostic = true; })
          } else {
            Button('返回').onClick(() => { this.send(5); })
          }
        }.height(48)
      }
    }
    .padding({ top: 10, bottom: 10 })
    .width('100%')
    .height('100%')
    .backgroundColor('#101928')
  }
}

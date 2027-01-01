import hrk from 'libentry.so';

@Entry
@Component
struct Index {
  @State result: string = '正在检查时间轴';

  aboutToAppear(): void {
    const data = hrk.tablet(13, this.getUIContext().getHostContext()?.filesDir ?? '').split('|');
    this.input = Number(data[0]);
    this.visual = Number(data[1]);
    this.message = data[2];
    this.best = hrk.tablet(16);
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
    clearInterval(this.timer);
    this.timer = setInterval(() => {
      this.status = hrk.tablet(0);
      if (this.status.startsWith('加载失败')) {
        this.message = this.status;
        this.back();
      }
    }, 16);
  }

  onPageHide(): void {
    this.request++;
    clearInterval(this.timer);
    hrk.tablet(3);
  }

  @State wide: boolean = true;
  @State small: boolean = false;
  @State detail: boolean = false;
  @State editing: boolean = false;
  @State previewing: boolean = false;
  @State measuring: boolean = false;
  @State input: number = 0;
  @State visual: number = 0;
  @State draftInput: number = 0;
  @State draftVisual: number = 0;
  @State best: string = '—';
  @State message: string = '';
  private titles: string[] = ['Tap 30', '双轨 · 普通', '双轨 · 进阶'];

  private back(): void {
    this.request++;
    this.session++;
    this.status = hrk.tablet(5);
    this.measuring = false;
    this.diagnostic = false;
    this.best = hrk.tablet(16 + this.level);
  }

  onBackPress(): boolean {
    if (this.measuring || this.diagnostic || !this.status.startsWith('就绪')) {
      this.back();
    } else if (this.editing) {
      this.editing = false;
    } else if (!this.wide && this.detail) {
      this.detail = false;
    } else {
      return false;
    }
    return true;
  }

  @Builder
  catalog() {
    Column({ space: 14 }) {
      Text('离线曲库').fontSize(28).fontWeight(FontWeight.Bold).fontColor('#FFFFFF')
      ForEach(this.titles, (title: string, i: number) => {
        Button(title).width('100%').height(56)
          .backgroundColor(this.level === i ? '#6EE7C6' : '#263950')
          .fontColor(this.level === i ? '#101928' : '#FFFFFF')
          .onClick(() => {
            this.level = i;
            this.detail = true;
            this.best = hrk.tablet(16 + i);
          })
      })
      Row({ space: 12 }) {
        Button('偏移校准').onClick(() => {
          this.draftInput = this.input;
          this.draftVisual = this.visual;
          this.message = '';
          this.editing = true;
        })
        Button('M1 诊断').enabled(this.wide).onClick(() => { this.diagnostic = true; })
      }
    }.width(this.wide ? '36%' : '90%').padding(16)
  }

  @Builder
  song() {
    Column({ space: 20 }) {
      Text(this.titles[this.level]).fontSize(32).fontWeight(FontWeight.Bold).fontColor('#FFFFFF')
      Text('最佳成绩   ' + this.best).fontSize(24).fontColor('#6EE7C6')
      Text(this.level === 0 ? '四拍预备 · 色块到达横线时轻点 · 左右同时出现时双指同押' :
        '四拍预备 · 横条轻点 · 菱形接住 · 箭头快滑 · 长条按住跟随圆靶 · 双线同押')
        .fontSize(17).fontColor('#B6C4D9')
      Text('输入 ' + this.input + ' ms     画面 ' + this.visual + ' ms').fontColor('#B6C4D9')
      Row({ space: 12 }) {
        Button('开始练习').backgroundColor('#6EE7C6').fontColor('#101928').onClick(() => { this.send(20); })
        Button('自动演奏').onClick(() => { this.send(21); })
      }
      if (!this.wide) {
        Button('返回选曲').onClick(() => { this.detail = false; })
      }
    }.width(this.wide ? '60%' : '96%').padding(16)
  }

  @Builder
  settingsPanel() {
    Column({ space: 12 }) {
      Text('偏移校准').fontSize(26).fontColor('#FFFFFF')
      Text('输入   ' + this.draftInput + ' ms   ·   偏晚时调大').fontColor('#6EE7C6')
      Slider({ min: -150, max: 150, step: 1, value: this.draftInput })
        .onChange((v: number) => { this.draftInput = Math.round(v); })
      Text('画面   ' + this.draftVisual + ' ms   ·   调大使画面提前').fontColor('#6EE7C6')
      Slider({ min: -150, max: 150, step: 1, value: this.draftVisual })
        .onChange((v: number) => { this.draftVisual = Math.round(v); })
      Text('先听音跟拍 20 次，前 4 次热身。再对照闪标调画面，闪标晚就调大，早就调小。')
        .fontColor('#FFFFFF')
      Row({ space: 10 }) {
        Button('听音跟拍').onClick(() => {
          this.previewing = false;
          this.measuring = true;
          this.status = hrk.tablet(15, this.draftInput, this.draftVisual);
        })
        Button('音画预览').onClick(() => {
          this.previewing = true;
          this.measuring = true;
          this.status = hrk.tablet(51, this.draftInput, this.draftVisual);
        })
      }
      Row({ space: 10 }) {
        Button('取消').onClick(() => { this.editing = false; })
        Button('归零').onClick(() => { this.draftInput = 0; this.draftVisual = 0; })
        Button('确认').onClick(() => {
          this.message = hrk.tablet(14, this.draftInput, this.draftVisual);
          if (this.message.startsWith('已保存')) {
            this.input = this.draftInput;
            this.visual = this.draftVisual;
            this.editing = false;
          }
        })
      }
    }.width('92%').constraintSize({ maxWidth: 620 }).padding(12)
  }

  build() {
    Column({ space: 8 }) {
      if (!this.small) {
        Row({ space: 16 }) {
          Text(this.diagnostic ? 'PFH  /  M1' : 'PFH   /   ' + this.titles[this.level])
            .fontSize(19).fontWeight(FontWeight.Bold).fontColor('#FFFFFF')
          Text(this.result).fontSize(15).fontColor('#6EE7C6')
          Text(this.status.startsWith('就绪') && !this.diagnostic ?
            this.message + (this.status.includes('重校') ? '  输出变化，请重校' : '') : this.status)
            .layoutWeight(1).maxLines(3).minFontSize(12).maxFontSize(18).fontColor('#FFFFFF')
        }.width('96%').height(58)
      }
      Stack() {
        if (this.mounted) {
          XComponent({ id: 'stage', type: XComponentType.SURFACE, libraryname: 'entry' })
            .width('100%').height('100%')
        }
        if (this.status.startsWith('就绪') && !this.diagnostic && !this.measuring) {
          Scroll() {
            Row() {
              if (this.editing) {
                this.settingsPanel()
              } else {
                if (this.wide || !this.detail) {
                  this.catalog()
                }
                if (this.wide || this.detail) {
                  this.song()
                }
              }
            }.width('100%').justifyContent(FlexAlign.SpaceEvenly)
          }.height('100%').backgroundColor('#101928')
        }
      }.width('100%').layoutWeight(1)
      if (this.small || (this.diagnostic && !this.wide)) {
        Text('请扩大窗口').fontColor('#FFFFFF')
        Button('退出').onClick(() => { this.back(); this.editing = false; this.detail = false; })
      } else if (this.measuring) {
        Row({ space: 12 }) {
          if (this.status.startsWith('建议')) {
            Button('采用建议').onClick(() => {
              this.draftInput = Number(this.status.split(' ')[1]);
              this.back();
            })
          } else if (this.status.startsWith('播放')) {
            Text(this.previewing ? '观察闪标与声音，无需点击' : '跟随声音轻点画面 20 次').fontColor('#FFFFFF')
          }
          Button('返回调整').onClick(() => { this.back(); })
        }.height(48)
      } else if (this.diagnostic) {
        Row({ space: 14 }) {
          Button('低时延 ×10').onClick(() => { this.status = hrk.tablet(1); })
          Button('轮间断开').onClick(() => { this.status = hrk.tablet(50); })
          Button('普通 ×10').onClick(() => { this.status = hrk.tablet(2); })
          Button('暂停').onClick(() => { this.status = hrk.tablet(3); })
          Button('继续').onClick(() => { this.status = hrk.tablet(4); })
          Button('重建画面').onClick(() => {
            this.mounted = false;
            setTimeout(() => { this.mounted = true; }, 350);
          })
          Button('返回练习').onClick(() => { this.back(); })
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
          if (this.status.startsWith('播放') || this.status.startsWith('暂停')) {
            Button(this.status.startsWith('播放') ? '暂停' : '继续')
              .onClick(() => { this.send(this.status.startsWith('播放') ? 3 : 4); })
          } else if (!this.status.startsWith('就绪')) {
            Button('重试').onClick(() => { this.send(20); })
            if (this.status.startsWith('结算')) {
              Button('回放').onClick(() => { this.send(22); })
            }
          }
          if (!this.status.startsWith('就绪')) {
            Button('返回').onClick(() => { this.back(); })
          }
        }.height(48)
      }
    }
    .padding({ top: 8, bottom: 8 })
    .width('100%').height('100%').backgroundColor('#101928')
    .onAreaChange((oldArea: Area, area: Area) => {
      this.wide = Number(area.width) >= 840;
      this.small = Number(area.width) < 360 || Number(area.height) < 250;
      if (this.small || (this.diagnostic && !this.wide)) {
        this.request++;
        this.status = hrk.tablet(3);
      }
    })
  }
}

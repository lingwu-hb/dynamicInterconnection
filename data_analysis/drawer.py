import matplotlib
import matplotlib.pyplot as plt
import numpy as np
from brokenaxes import brokenaxes
from mpl_toolkits.axes_grid1.inset_locator import inset_axes
from mpl_toolkits.axes_grid1.inset_locator import mark_inset


def __draw_title(pic, pic_id, title_fontsize):
    if 'title' in pic.keys():
        plt.title(pic['title'], fontsize=title_fontsize,
        y=-0.3,
        # y=-0.25,
        # y=-0.2,
        # y=-0.45,
        # fontweight='bold'
        )


def __draw_label(pic, pic_id, label_fontsize):
    if 'xlabel' in pic.keys():
        plt.xlabel(pic['xlabel'], fontsize=label_fontsize,
        # fontweight='bold'
        )
    if 'ylabel' in pic.keys():
        plt.ylabel(pic['ylabel'], fontsize=label_fontsize,
        # fontweight='bold'
        )


def __set_ticks(ticks_fontsize):
    plt.xticks(size=ticks_fontsize,
               # fontweight='bold'
               )
    plt.yticks(size=ticks_fontsize,
               # fontweight='bold'
               )


def __draw_legend(pic, pic_id, fig, legend_fontsize):
    # if pic_id == 0:
    #     fig.legend(ncols=6, fontsize=legend_fontsize, loc='upper center',
    #                framealpha=False,
    #                bbox_to_anchor=(0.51, 1.13),
    #                prop={'weight': 'bold', 'size': legend_fontsize})
    return


from collections import OrderedDict


def __direct_draw_global_legend(fig, legend):
    # 创建全局图例
    fig.legend(
        handles=legend['handles'],
        # labels=legend['label'],
        ncols=legend['ncols'],
        loc='upper center',
        bbox_to_anchor=legend['bbox_to_anchor'],
        prop=legend['prop'],
        labelspacing=legend['labelspacing'],
        columnspacing=legend['columnspacing'],
        frameon=False
    )


def __draw_global_legend(fig, legend_nclols, legend_fontsize):
    # 收集所有子图的图例元素
    all_handles = []
    all_labels = []

    for ax in fig.axes[:2]:  # 仅处理前两个子图
        handles, labels = ax.get_legend_handles_labels()
        all_handles.extend(handles)
        all_labels.extend(labels)

    # 使用有序字典去重
    unique_entries = OrderedDict(zip(all_labels, all_handles))

    # 创建全局图例
    fig.legend(
        handles=unique_entries.values(),
        labels=unique_entries.keys(),
        # ncols=2,
        ncols=legend_nclols,
        loc='upper center',
        # bbox_to_anchor=(0.51, 1.13),  # x, y
        bbox_to_anchor=(0.51, 1.15),  # x, y
        # bbox_to_anchor=(0.51, 1.25),  # (x,y) main perf: cpu usage, latency
        # bbox_to_anchor=(0.51, 1.3),  # x, y
        prop={#'weight': 'bold',
              'size': legend_fontsize},
        frameon=False
    )


def __draw_text(pic, pic_id):
    if 'texts' in pic.keys():
        for t in pic['texts']:
            plt.text(t['x'], t['y'], t['label'], color=t['color'], fontsize=t['fontsize'])


def draw_line(pic, pic_id, rows, cols, fig,
              title_fontsize, label_fontsize, ticks_fontsize, legend_fontsize):
    plt.rcParams['font.family'] = 'Times New Roman'
    plt.subplot(rows, cols, pic_id + 1)
    ax = plt.gca()
    __draw_title(pic, pic_id, title_fontsize)
    __draw_label(pic, pic_id, label_fontsize)

    ymin = 1e9
    ymax = 0

    for line in pic['lines']:
        if len(line['y']) > 0:
            ymin = min(ymin, min(line['y']))
            ymax = max(ymax, max(line['y']))
        if 'marker' in line.keys():
            plt.plot(line['x'], line['y'], ls=line['ls'], marker=line['marker'],
                     lw=line['lw'], color=line['color'], alpha=line['alpha'], label=line['label'], )
            # zorder=50)
        else:
            plt.plot(line['x'], line['y'], ls=line['ls'], lw=line['lw'], color=line['color'], alpha=line['alpha'],
                     label=line['label'], )
            # zorder=50)
    if 'anno' in pic.keys():
        anno = pic['anno']
        ax.annotate(f"{anno['value']}",
                    xy=anno['xy'],
                    xytext=anno['xytext'],  # 使用相对坐标（0-1之间）
                    xycoords='axes fraction',
                    textcoords='axes fraction',
                    # arrowprops=dict(color='orange',  arrowstyle="->", linewidth=2),
                    arrowprops=dict(color=anno['color'], arrowstyle="->,head_width=0.1,head_length=0.2", linewidth=2),
                    ha='center', va='center',
                    fontsize=30,
                    weight='bold',
                    color='red',
                    fontname='Times New Roman', )
        # x_start = pic['anno']['start']
        # x_end = pic['anno']['end']
        # y_pos = 0.47
        # plt.annotate('', xy=(x_start-0.005, y_pos), xytext=(x_end+0.005, y_pos),
        #              xycoords='axes fraction',  # 使用轴相对坐标
        #              textcoords='axes fraction',  # 使用轴相对坐标
        #              arrowprops=dict(arrowstyle='<->', color='red', lw=1))
        # ax.plot([x_start, x_start], [y_pos - 0.02, y_pos + 0.02],
        #         color='red', transform=ax.transAxes,
        #         lw=3)  # 左竖线
        # ax.plot([x_end, x_end], [y_pos - 0.02, y_pos + 0.02],
        #         color='red', transform=ax.transAxes,
        #         lw=3)  # 右竖线
        # plt.text(x_end+0.1, y_pos+0.05,
        #          'Recovery',
        #          ha='center', color='red',
        #          transform=ax.transAxes,
        #          fontsize=30,
        #          weight='bold',
        #          fontname='Times New Roman')
    __set_ticks(ticks_fontsize)
    # plt.ylim(ymin=0, ymax=max(ymax * 1.5)

    plt.ylim(ymin=0, ymax=max(ymax * 1.5,100000))

    if 'inset_axes' in pic.keys():
        ax_inset = inset_axes(ax, width="40%", height="35%", loc='upper right',
                              bbox_to_anchor=(-0.1, -0.02, 1, 1),
                              bbox_transform=ax.transAxes)
        for line in pic['lines']:
            ax_inset.plot(line['x'], line['y'], ls=line['ls'], lw=line['lw'], color=line['color'], alpha=line['alpha'],
                     label=line['label'], )
        # 调整子坐标系的显示范围
        ax_inset.set_xlim(45, 55)
        ax_inset.set_ylim(110, 130)
        mark_inset(ax, ax_inset, loc1=2, loc2=4, fc="none", ec='k', lw=1)
        ax_inset.set_xticks([45, 50, 55], labels=['45', '50', '55'], size=20)
        ax_inset.set_yticks([110, 120, 130], labels=['100', '120', '130'], size=20)
        y_pos = 0.5
        ax_inset.annotate('', xy=(0.22, y_pos), xytext=(0.88, y_pos),
                     xycoords='axes fraction',  # 使用轴相对坐标
                     textcoords='axes fraction',  # 使用轴相对坐标
                     arrowprops=dict(arrowstyle='<->', color='red', lw=2))
        ax_inset.text(0.55, 0.6,
                 'Recovery',
                 ha='center', color='red',
                 transform=ax_inset.transAxes,
                 fontsize=30,
                 weight='bold',
                 fontname='Times New Roman')

    if 'areas' in pic.keys():
        for area in pic['areas']:
            plt.fill_between(area['x'], area['y1'], area['y2'],
                             facecolor=area['facecolor'],
                             alpha=area['alpha'])

    __draw_legend(pic, pic_id, fig, legend_fontsize)
    # plt.grid(linestyle='--', zorder=0)


def draw_scatter(pic, pic_id, rows, cols, fig,
                 title_fontsize, label_fontsize, ticks_fontsize, legend_fontsize):
    plt.subplot(rows, cols, pic_id + 1)
    ax = plt.gca()
    __draw_title(pic, pic_id, title_fontsize)
    __draw_label(pic, pic_id, label_fontsize)

    for scatter in pic['scatters']:
        plt.scatter(scatter['x'], scatter['y'], s=12, color=scatter['color'], label=scatter['label'], alpha=0.5)

    __set_ticks(ticks_fontsize)
    __draw_legend(pic, pic_id, fig, legend_fontsize)


def draw_barh(pic, pic_id, rows, cols, fig,
             title_fontsize, label_fontsize, ticks_fontsize, legend_fontsize):
    plt.rcParams['font.family'] = 'Times New Roman'
    plt.subplot(rows, cols, pic_id + 1)
    ax = plt.gca()
    __draw_label(pic, pic_id, label_fontsize)
    __draw_title(pic, pic_id, title_fontsize)
    # y_pos = [0.1, 0.17]
    y_pos = np.arange(len(pic['categories']))
    width = pic['width']
    bias = [-width/2-0.05, width/2+0.05]
    for i, barhs in enumerate([pic['barhs0'], pic['barhs1']]):
        bottom = barhs['bottom']
        for barh in barhs['data']:
            ax.barh(y_pos+bias[i],
                    barh['scales'],
                    left=bottom, label=barh['label'], color=barh['color'],
                    height=width,
                    edgecolor='black', linewidth=1.5,
                    )
            bottom = [b + d for b, d in zip(bottom, barh['scales'])]
        #
    ax.set_yticks(y_pos, pic['categories'])
    ax.set_xticks(pic['xticks'])
    __set_ticks(ticks_fontsize)

    # ax.set_ylim(0.06, 0.21)
    ax.spines['right'].set_visible(False)  # 隐藏右边框
    ax.spines['top'].set_visible(False)  # 隐藏上边框
    for spine in ax.spines.values():
        spine.set_linewidth(1.5)
    if 'arrows' in pic.keys():
        for arrow in pic['arrows']:
            print(arrow)
            ax.annotate(
                '',  # 空文本（仅显示箭头）
                xy=arrow['s'],  # 箭头终点
                xytext=arrow['e'],  # 箭头起点
                xycoords='axes fraction',
                textcoords='axes fraction',
                arrowprops=dict(
                    arrowstyle='->',  # 箭头样式
                    color='black',
                    linestyle='--',  # 虚线箭头
                    linewidth=2,
                    shrinkA=0, shrinkB=0  # 取消端点间距
                )
            )
            # ax.plot(arrow['x'], arrow['y'], arrow['style'],
            #         color='black', transform=ax.transAxes)


def draw_bar(pic, pic_id, rows, cols, fig,
             title_fontsize, label_fontsize, ticks_fontsize, legend_fontsize):
    plt.subplot(rows, cols, pic_id + 1)
    ax = plt.gca()
    __draw_title(pic, pic_id, title_fontsize)
    __draw_label(pic, pic_id, label_fontsize)

    bars = pic['bars']
    bars_plot = plt.bar(bars['x'], bars['y'], width=0.4, color=bars['color'], edgecolor=bars['edgecolor'], hatch=bars['hatch'], zorder=10, label=bars['label'])

    if 'show_text' in pic.keys() and pic['show_text']:
        for rect in bars_plot:
            height = rect.get_height()  # 获取条形图的高度
            ax.text(rect.get_x() + rect.get_width() / 2, height + 2,  # 设置文本位置
                    f'{height:.2f}',  # 显示数值（保留两位小数）
                    ha='center',  # 水平居中对齐
                    va='bottom',  # 垂直方向对齐方式（设置在条形上方）
                    fontsize=10)

    if ('axhline' in pic.keys()) and (pic['axhline'] is not None):
        plt.axhline(pic['axhline']['value'], color=pic['axhline']['color'], linestyle=pic['axhline']['ls'], lw=2)

    if 'twinx' in pic.keys():
        ax_t = ax.twinx()
        ax_t.plot(bars['x'], pic['twinx']['value'],
                color=pic['twinx']['color'], marker=pic['twinx']['marker'],
                linestyle=pic['twinx']['ls'])

        ax_t.set_ylabel(pic['twinx']['ylabel'], color=pic['twinx']['color'], fontsize=label_fontsize)
        ax_t.tick_params(axis='y', labelcolor=pic['twinx']['color'])
        ax_t.set_ylim(0, max(pic['twinx']['value'])*1.3)

    __set_ticks(ticks_fontsize)

    plt.ylim(ymin=0)
    # plt.ylim(ymin=0, ymax=1000)
    plt.ticklabel_format(style='sci', scilimits=(-1, 1), axis='y', useMathText=True)
    ax.yaxis.get_offset_text().set(size=13)

    __draw_text(pic, pic_id)
    __draw_legend(pic, pic_id, fig, legend_fontsize)

    ax.axes.xaxis.set_ticklabels([])
    plt.grid(linestyle='--', axis='y', zorder=0)


def draw_multi_bar(pic, pic_id, rows, cols, fig,
                   title_fontsize, label_fontsize, ticks_fontsize, legend_fontsize):
    plt.rcParams['font.family'] = 'Times New Roman'
    plt.subplot(rows, cols, pic_id + 1)

    ax = plt.gca()
    if 'log' in pic.keys():
        ax.set_yscale('log')
    __draw_title(pic, pic_id, title_fontsize)
    __draw_label(pic, pic_id, label_fontsize)

    x = pic['x']
    bars_ls = pic['bars_ls']
    xlen = np.arange(len(x))
    n = len(bars_ls)
    width = pic['width']
    # width = 0.4
    for t, bars in enumerate(bars_ls):
        if 'multi' in bars.keys():
            prev = None
            for data in bars['data']:
                ax_abr = ax.bar(
                    xlen - ((n - 1) / 2 - t) * width,
                    data['y'],
                    width=width,
                    color=data['color'],
                    hatch=data['hatch'],
                    ec='black',
                    zorder=100,
                    label=data['label'],
                    bottom=prev
                )
                if prev is None:
                    prev = data['y']
                else:
                    prev = list(map(lambda x, y: x + y, prev, data['y']))
        else:
            ax_abr = ax.bar(
                xlen - ((n - 1) / 2 - t) * width,
                bars['y'],
                # yerr=bars['err'],
                # capsize=2,
                width=width,
                color=bars['color'],
                hatch=bars['hatch'],
                ec='black',
                zorder=100,
                label=bars['label'],
                linewidth=1.5,
            )
        if 'show_text' in pic.keys():
            ax.bar_label(ax_abr, fmt='%d', label_type='edge', fontsize=12)

    if ('axhline' in pic.keys()) and (pic['axhline'] is not None):
        plt.axhline(pic['axhline']['value'], color=pic['axhline']['color'], linestyle=pic['axhline']['ls'])

    if 'y_sci' in pic.keys():
        plt.ticklabel_format(style='sci', scilimits=(-1, 2), axis='y')
        ax.yaxis.get_offset_text().set(size=ticks_fontsize)

    if 'outlier' in pic.keys():
        plt.ylim(ymin=pic['ymin'], ymax=pic['ymax'])
        for anno in pic['outlier']:
            ax.annotate(f"{anno['value']}",
                        xy=anno['xy'],
                        xytext=anno['xytext'],  # 使用相对坐标（0-1之间）
                        xycoords='axes fraction',
                        textcoords='axes fraction',
                        # arrowprops=dict(color='orange',  arrowstyle="->", linewidth=2),
                        arrowprops=dict(color=anno['color'], arrowstyle="->", linewidth=2),
                        ha='center', va='center',
                        fontsize=25,
                        weight='bold',
                        fontname='Times New Roman',)
    elif 'ymax' in pic.keys():
        plt.ylim(ymin=pic['ymin'], ymax=pic['ymax'])
    else:
        plt.ylim(ymin=0)

    __draw_text(pic, pic_id)
    __draw_legend(pic, pic_id, fig, legend_fontsize)

    if 'x' in pic.keys():
        x_pos = np.arange(len(pic['x']))
        ax.set_xticks(x_pos,)
        if 'x_rotation' in pic.keys():
            ax.set_xticklabels(pic['x'], size=ticks_fontsize, rotation=45,
                               #fontweight='bold'
                              )
        else:
            ax.set_xticklabels(pic['x'], size=ticks_fontsize,
                               # fontweight='bold'
                               )

    for label in ax.get_yticklabels():  # y 轴刻度加粗
        label.set_fontsize(ticks_fontsize)
    #     label.set_fontweight('bold')  # 加粗
    for spine in ax.spines.values():
        spine.set_linewidth(1.5)
    if 'xlim' in pic.keys():
        ax.set_xlim(pic['xlim']['s'], pic['xlim']['e'])
    ax.set_xlim(-0.5, 1.5)

    plt.grid(linestyle='--', axis='y', zorder=0)


func_table = {
    'line': draw_line,
    'scatter': draw_scatter,
    'bar': draw_bar,
    'multi_bar': draw_multi_bar,
    'barh': draw_barh,
}


def draw_pictures(type, pictures, suptitle, rows=1,
                  figsize=(12, 6), suptitle_fontsize=16, dpi=300,  # 主图配置
                  title_fontsize=30, label_fontsize=30, ticks_fontsize=25, legend_fontsize=30,  # 子图配置
                  legend_nclols=2,
                  savepath='tmp', wspace=0.6, show_legend=True,
                  legend=None):
    fig = plt.figure(figsize=figsize, dpi=dpi)
    num = len(pictures)  # 子图数量
    cols = (num + rows - 1) // rows
    for pic_id in range(num):
        if type not in func_table.keys():
            print(f'Invalid picture type! type={type}')
            return
        func_table[type](pic=pictures[pic_id], pic_id=pic_id, rows=rows, cols=cols, fig=fig,
                         title_fontsize=title_fontsize, label_fontsize=label_fontsize, ticks_fontsize=ticks_fontsize, legend_fontsize=legend_fontsize)
    if legend is not None:
        __direct_draw_global_legend(fig, legend)
    elif show_legend:
        __draw_global_legend(fig, legend_nclols, legend_fontsize)
    plt.subplots_adjust(left=0.3, right=0.9, top=0.9, bottom=0.1)
    plt.tight_layout()
    # fig.subplots_adjust(wspace=wspace)
    # plt.show()  # 在 matplotlib 边栏上显示
    plt.savefig(f'{savepath}/{suptitle}.pdf', bbox_inches='tight')
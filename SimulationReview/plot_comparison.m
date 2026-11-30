folder=fileparts(mfilename('fullpath'));
names={'VGS11','VGS18','VGS12','VGS20','VXY','I_DC','VX'};
vars={'record_50','record_53','record_48','record_47','record_51','record_52','record_49'};
f=figure('Visible','off','Position',[100 100 1300 900]);
tiledlayout(4,2);
for k=1:numel(names)
 nexttile; hold on;
 for trial=1:2
  d=load(fullfile(folder,sprintf('trial%d.mat',trial)),'out');
  ts=d.out.get(vars{k});
  plot(ts.Time,ts.Data,'LineWidth',1);
 end
 title(names{k},'Interpreter','none'); xlabel('Time (s)');
 if strcmp(names{k},'I_DC'), ylabel('A'); else, ylabel('V'); end
 grid on;
end
legend('Original saved model','C42/C45 reconnected');
exportgraphics(f,fullfile(folder,'comparison.png'),'Resolution',140);
close(f);
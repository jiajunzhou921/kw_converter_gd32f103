function review_bridge
folder = fileparts(mfilename('fullpath'));
cd(folder);
set_param(0,'CacheFolder',fullfile(folder,'cache'),'CodeGenFolder',fullfile(folder,'codegen'));
mdl='PWR8X_Bridge_hardware_change_ee';
load_system(fullfile(folder,[mdl '.slx']));
fid=fopen(fullfile(folder,'review_results.txt'),'w');
cleanup=onCleanup(@()fclose(fid));
blocks=find_system(mdl,'SearchDepth',1,'Type','Block');
for k=1:numel(blocks)
 b=blocks{k};
 if contains(get_param(b,'Name'),'MOSFET')
  p=get_param(b,'DialogParameters');
  keys=fieldnames(p);
  fprintf(fid,'MOS %s\n',b);
  for j=1:numel(keys)
   if contains(lower(keys{j}),'diode') || contains(lower(keys{j}),'body') || strcmp(keys{j},'diodeType')
    fprintf(fid,' %s = %s\n',keys{j},get_param(b,keys{j}));
   end
  end
 end
end
fprintf(fid,'Solver=%s, Type=%s, MaxStep=%s\n',get_param(mdl,'Solver'),get_param(mdl,'SolverType'),get_param(mdl,'MaxStep'));
for name={'Capacitor','Capacitor2'}
 b=[mdl '/' name{1}]; ph=get_param(b,'PortHandles');
 fprintf(fid,'%s left port line=%g; right port line=%g\n',name{1},get_param(ph.LConn(1),'Line'),get_param(ph.RConn(1),'Line'));
end
% Log the real converter outputs without changing any physical parameter.
conv=find_system(mdl,'SearchDepth',1,'Type','Block');
for k=1:numel(conv)
 b=conv{k};
 if contains(get_param(b,'Name'),'PS-Simulink')
  ph=get_param(b,'PortHandles');
  if ~isempty(ph.Outport)
   name=sprintf('record_%d',k);
   add_block('simulink/Sinks/To Workspace',[mdl '/' name], 'VariableName',name,'SaveFormat','Timeseries');
   sink=get_param([mdl '/' name],'PortHandles');
   add_line(mdl,ph.Outport(1),sink.Inport(1),'autorouting','on');
   fprintf(fid,'LOG %s = %s\n',name,b);
  end
 end
end
for trial=1:2
 if trial==2
  cap=get_param([mdl '/Capacitor'],'PortHandles');
  q=find_system(mdl,'SearchDepth',1,'Name',sprintf('NPN Bipolar\nTransistor'));
  qh=get_param(q{1},'PortHandles');
  add_line(mdl,qh.LConn(1),cap.LConn(1),'autorouting','on');
  cap=get_param([mdl '/Capacitor2'],'PortHandles');
  q=find_system(mdl,'SearchDepth',1,'Name',sprintf('NPN Bipolar\nTransistor1'));
  qh=get_param(q{1},'PortHandles');
  add_line(mdl,qh.LConn(1),cap.LConn(1),'autorouting','on');
 end
 fprintf(fid,'\nTRIAL %d\n',trial);
 fprintf('Running comparison %d of 2\n',trial);
 out=sim(mdl,'StopTime','0.06','ReturnWorkspaceOutputs','on');
 save(fullfile(folder,sprintf('trial%d.mat',trial)),'out');
 vars=out.who;
 for j=1:numel(vars)
  if startsWith(vars{j},'record_')
   ts=out.get(vars{j}); v=ts.Data(:);
   fprintf(fid,'%s: min=%.9g, max=%.9g, final=%.9g\n',vars{j},min(v),max(v),v(end));
  end
 end
end
% Store only the corrected review copy, leaving the supplied file untouched.
save_system(mdl,fullfile(folder,[mdl '.slx']));
fprintf(fid,'Corrected review copy saved. No periodic source was added.\n');
close_system(mdl,0);
end
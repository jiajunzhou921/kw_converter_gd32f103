function verify_xy_repair
folder=fileparts(mfilename('fullpath'));
cd(folder);
set_param(0,'CacheFolder',fullfile(folder,'cache'),'CodeGenFolder',fullfile(folder,'codegen'));
mdl='PWR8X_latest_XY_separated';
load_system(fullfile(folder,[mdl '.slx']));
closeModel=onCleanup(@()close_system(mdl,0));
fid=fopen(fullfile(folder,'xy_repair_results.txt'),'w');
closeReport=onCleanup(@()fclose(fid));
blocks=find_system(mdl,'SearchDepth',1,'Type','Block');
for k=1:numel(blocks)
    b=blocks{k};
    if contains(get_param(b,'Name'),'PS-Simulink')
        ph=get_param(b,'PortHandles'); sid=get_param(b,'SID');
        sink=add_block('simulink/Sinks/To Workspace',[mdl '/audit_' sid], ...
            'VariableName',['audit_' sid],'SaveFormat','Timeseries');
        sh=get_param(sink,'PortHandles');
        add_line(mdl,ph.Outport(1),sh.Inport(1),'autorouting','on');
        fprintf(fid,'audit_%s = %s\n',sid,get_param(b,'Name'));
    end
end
set_param(mdl,'SimscapeLogType','all','SimscapeLogName','simlog_latest', ...
    'SimscapeLogDecimation',10,'SimscapeLogLimitData','off');
out=sim(mdl,'StopTime','0.06','ReturnWorkspaceOutputs','on');
save(fullfile(folder,'latest_wiring_trial2.mat'),'out','-v7.3');
vars=out.who;
for k=1:numel(vars)
    if startsWith(vars{k},'audit_')
        ts=out.get(vars{k}); a=ts.Data(:);
        fprintf(fid,'%s min=%g max=%g final=%g\n',vars{k},min(a),max(a),a(end));
    end
end
for id={'Capacitor1','Capacitor3'}
    a=out.simlog_latest.(id{1}).vc.series.values('V');
    fprintf(fid,'%s vc first=%g max=%g final=%g\n',id{1},a(1),max(a),a(end));
end
save_system(mdl,fullfile(folder,[mdl '.slx']));
fprintf('X/Y repair simulation complete.\n');
end

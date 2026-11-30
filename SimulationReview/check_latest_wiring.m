function check_latest_wiring
folder=fileparts(mfilename('fullpath'));
cd(folder);
set_param(0,'CacheFolder',fullfile(folder,'cache'),'CodeGenFolder',fullfile(folder,'codegen'));
source='D:/A_zbdz_project/kw_converter/PWR8X_Simulink/PWR8X_Bridge_hardware_change_ee.slx';
mdl='PWR8X_latest_wiring_check';
copyfile(source,fullfile(folder,[mdl '.slx']));
load_system(fullfile(folder,[mdl '.slx']));
closeModel=onCleanup(@()close_system(mdl,0));
fid=fopen(fullfile(folder,'latest_wiring_results.txt'),'w');
closeReport=onCleanup(@()fclose(fid));
blocks=find_system(mdl,'SearchDepth',1,'Type','Block');
for k=1:numel(blocks)
    b=blocks{k};
    if contains(get_param(b,'Name'),'PS-Simulink')
        ph=get_param(b,'PortHandles');
        sid=get_param(b,'SID');
        sink=add_block('simulink/Sinks/To Workspace',[mdl '/audit_' sid], ...
            'VariableName',['audit_' sid],'SaveFormat','Timeseries');
        sh=get_param(sink,'PortHandles');
        add_line(mdl,ph.Outport(1),sh.Inport(1),'autorouting','on');
        fprintf(fid,'audit_%s = %s\n',sid,get_param(b,'Name'));
    end
end
for trial=1:2
    fprintf(fid,'\nTRIAL %d\n',trial);
    if trial==2
        x=port(mdl,'59','rconn',2);
        root=rootLine(get_param(x,'Line'));
        delete_line(root);
        % These are the two separate nets in the earlier saved user model.
        % Each group was also checked against the schematic node mapping.
        xnet={'59#rconn:2','160#lconn:1','72#lconn:1','117#lconn:1', ...
            '105#rconn:2','102#lconn:1','84#lconn:1','83#rconn:1', ...
            '80#rconn:1','78#rconn:1','68#rconn:1','66#rconn:2','60#rconn:1'};
        ynet={'61#rconn:2','117#rconn:2','104#rconn:1','107#rconn:2', ...
            '101#lconn:1','89#rconn:1','91#lconn:1','90#rconn:1', ...
            '75#rconn:1','77#rconn:1','94#rconn:2','62#rconn:1'};
        joinNet(mdl,xnet); joinNet(mdl,ynet);
    end
    for sid={'59','61','117'}
        for spec={'lconn',1;'rconn',2}'
            try
                ph=port(mdl,sid{1},spec{1},spec{2});
                fprintf(fid,'SID%s %s%d root_line=%g\n',sid{1},spec{1},spec{2}, ...
                    rootLine(get_param(ph,'Line')));
            catch
            end
        end
    end
    set_param(mdl,'SimscapeLogType','all','SimscapeLogName','simlog_latest', ...
        'SimscapeLogDecimation',10,'SimscapeLogLimitData','off');
    fprintf('Running latest wiring trial %d\n',trial);
    out=sim(mdl,'StopTime','0.06','ReturnWorkspaceOutputs','on');
    save(fullfile(folder,sprintf('latest_wiring_trial%d.mat',trial)),'out','-v7.3');
    vars=out.who;
    for j=1:numel(vars)
        if startsWith(vars{j},'audit_')
            ts=out.get(vars{j}); a=ts.Data(:);
            fprintf(fid,'%s min=%g max=%g final=%g\n',vars{j},min(a),max(a),a(end));
        end
    end
    for id={'Capacitor1','Capacitor3'}
        n=out.simlog_latest.(id{1}).vc;
        a=n.series.values('V');
        fprintf(fid,'%s vc: first=%g max=%g final=%g\n',id{1},a(1),max(a),a(end));
    end
end
save_system(mdl,fullfile(folder,[mdl '.slx']));
fprintf('Latest wiring check complete.\n');
end

function joinNet(mdl,ports)
for k=2:numel(ports)
    add_line(mdl,decodePort(mdl,ports{1}),decodePort(mdl,ports{k}),'autorouting','on');
end
end

function h=decodePort(mdl,spec)
t=regexp(spec,'(\d+)#(\w+):(\d+)','tokens','once');
h=port(mdl,t{1},t{2},str2double(t{3}));
end

function h=port(mdl,sid,kind,index)
b=Simulink.ID.getHandle([mdl ':' sid]);
ph=get_param(b,'PortHandles');
keys=fieldnames(ph); key=keys{strcmpi(keys,kind)};
h=ph.(key)(index);
end

function h=rootLine(h)
if h<0, return; end
while true
    p=get_param(h,'LineParent');
    if p<0, return; end
    h=p;
end
end

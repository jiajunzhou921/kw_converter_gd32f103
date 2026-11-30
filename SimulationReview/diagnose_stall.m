function diagnose_stall(selectedCases)
% Diagnostic experiments only. The user's original model is never saved.
folder = fileparts(mfilename('fullpath'));
cd(folder);
set_param(0,'CacheFolder',fullfile(folder,'cache'),'CodeGenFolder',fullfile(folder,'codegen'));
mdl = 'PWR8X_Bridge_hardware_change_ee';
load_system(fullfile(folder,[mdl '.slx']));
closeModel = onCleanup(@()close_system(mdl,0));
if nargin<1
    selectedCases={'dc48_long','dc325'};
    reportName='stall_diagnostics.txt';
else
    reportName='stall_startup_diagnostics.txt';
end
fid = fopen(fullfile(folder,reportName),'w');
closeReport = onCleanup(@()fclose(fid));
set_param(mdl,'SimscapeLogType','all','SimscapeLogName','simlog_stall', ...
    'SimscapeLogDecimation',10,'SimscapeLogLimitData','off');
blocks = find_system(mdl,'SearchDepth',1,'Type','Block');
for k=1:numel(blocks)
    b=blocks{k};
    if contains(get_param(b,'Name'),'MOSFET')
        fprintf(fid,'%s: body diode setting Di_param=%s, Vth=%s\n', ...
            get_param(b,'Name'),get_param(b,'Di_param'),get_param(b,'Vth'));
    end
end
cases = { 'dc48_long',48,0,0,0.5; 'dc325',325,0,0,0.2; ...
    'dc48_C40seed_verified',48,10,0,0.5; 'dc48_startup',48,0,0,0.06 };
for k=1:size(cases,1)
    name=cases{k,1};
    if ~ismember(name,selectedCases), continue; end
    set_param([mdl '/DC Voltage Source'],'DC',num2str(cases{k,2}));
    for c=1:2
        capName={'Capacitor1','Capacitor3'};
        b=[mdl '/' capName{c}];
        set_param(b,'v',num2str(cases{k,c+2}),'v_priority','High','v_specify','on', ...
            'vc',num2str(cases{k,c+2}),'vc_priority','High','vc_specify','on');
    end
    fprintf('\nRunning %s\n',name); fprintf(fid,'\nCASE %s\n',name);
    try
        out=sim(mdl,'StopTime',num2str(cases{k,5}),'ReturnWorkspaceOutputs','on');
        save(fullfile(folder,[name '.mat']),'out','-v7.3');
        variables=out.who;
        for v=1:numel(variables)
            if startsWith(variables{v},'record_')
                ts=out.get(variables{v}); a=ts.Data(:); t=ts.Time(:);
                tail=a(t>=max(t)*0.8);
                fprintf(fid,'%s: min=%g max=%g final=%g late_min=%g late_max=%g\n', ...
                    variables{v},min(a),max(a),a(end),min(tail),max(tail));
            end
        end
        root=out.get('simlog_stall');
        ids=root.childIds;
        fprintf(fid,'Simscape components: %s\n',strjoin(ids,', '));
        for j=1:numel(ids)
            if contains(ids{j},{'MOSFET','Capacitor','NPN','DC_Voltage','Diode'})
                dumpNode(fid,root.(ids{j}),ids{j},0);
            end
        end
    catch err
        fprintf(fid,'FAILED: %s\n',getReport(err,'extended','hyperlinks','off'));
        fprintf('FAILED %s: %s\n',name,err.message);
    end
end
fprintf('Stall diagnostics complete.\n');
end

function dumpNode(fid,node,path,depth)
ids=node.childIds;
if isempty(ids)
    try
        a=node.series.values; a=a(:);
        if ~isempty(a)
            t=node.series.time;
            fprintf(fid,'%s [%s]: t_first=%g t_final=%g first=%g min=%g max=%g final=%g\n', ...
                path,node.series.unit,t(1),t(end),a(1),min(a),max(a),a(end));
        end
    catch err
        fprintf(fid,'%s: log read error %s\n',path,err.message);
    end
elseif depth<3
    for k=1:numel(ids)
        dumpNode(fid,node.(ids{k}),[path '.' ids{k}],depth+1);
    end
end
end

folder=fileparts(mfilename('fullpath'));
for trial=1:2
 load(fullfile(folder,sprintf('trial%d.mat',trial)),'out');
 fprintf('TRIAL %d\n',trial); disp(out); disp(out.who);
end
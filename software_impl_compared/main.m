function p = safe_ranksum(x, y)
    % Remove NaNs
    x = x(~isnan(x)); 
    y = y(~isnan(y));

    % If either array is empty, return NaN instead of crashing
    if isempty(x) || isempty(y)
        p = NaN;
        return;
    end

    % Otherwise call MATLAB ranksum normally
    p = ranksum(x, y);
end


clear all
clear;
delete('*.fig');
delete('*.mat');
% mex cec17_func.cpp -DWINDOWS
func_num=1;
D=30;
Xmin=-100;
Xmax=100;
pop_size=40; %Should be 30 - or 100 standard
% Converted to 100 from 1000
%iter_max=2000; %1000 or more 2000, 3000 
iter_max=1000;

% PF-CFO 30Î¬µü´ú6000´Î£¬10Î¬µü´ú7000´Î£¬Á£×ÓÊýÁ¿60£¬µ«ÊÇPF-CFOµÄ×Ô¼º¾ö¶¨
% TN =1;

tic;
x= 0.55;
for i=1:1000000
x=x + x; x=x/2; x=x*x; x=sqrt(x); x=log(x); x=exp(x); x=x/(x+2);
end
T0 = toc;

for TN = 1:1 % ²âÊÔ¶àÉÙ´Î % Loop determining the number of times we are running this experiment
	for cec =3:3          % Loop determining the number of groups of benchmark functions (our objective functions) by which to compare the algorithms
        
        fhd = @basic_funcs;   % our new fast benchmark
        Fnum = 6;
        cecversion = cec;


		winpso = 0;
		winpfcfo = 0;
		wincfo = 0;
		winaso = 0;
		wingsa = 0;
		winga = 0;
		winsca = 0;
		winde = 0;
		winba = 0;
		winbh = 0;
		winDElevy = 0;
        
		for i=1:Fnum   %For each function in the selected version of CEC benchmark functions.
			value_PSO_mean = 0;
			value_DE_mean = 0;
			value_SCA_mean =0;
			value_GA_mean = 0;
			value_GSA_mean = 0;
			value_BA_mean = 0;
			value_ASO_mean = 0;
			value_BH_mean = 0;
			value_CFO_mean =0;
			value_PFCFO_mean = 0;
			value_RCFO_mean = 0;
			value_DE_levy_mean =0;
			value_DE_chaotic_mean=0;
		%     value_DE_func_our_mean = 0;
			func_num=i;
			runs=51; %51
			for j=1:runs %Run each objective function 51 times
				
				tic;
				[gbest_pso,gbestval_pso,FES_pso]= PSO_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('PSO.mat','value_PSO');
				value_PSO_mean = value_PSO_mean + value_PSO;
				PSO(j) = value_PSO(iter_max);
				T_PSO(j) = toc;
		%         

				tic;
				[gbest_de,gbestval_de,fitcount_de]= DE_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('DE.mat','value_DE');
				value_DE_mean = value_DE_mean + value_DE;
				DE(j) = value_DE(iter_max);
				T_DE(j) = toc;
		%         
				tic;
				[gbest_GA,gbestval_GA]= GA_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('GA.mat','value_GA');
				value_GA_mean = value_GA_mean + value_GA;
				GA(j) = value_GA(iter_max);
				T_GA(j) = toc;
		%         

				tic;
				[gbest_GSA,gbestval_GSA]= GSA_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('GSA.mat','value_GSA');
				value_GSA_mean = value_GSA_mean + value_GSA;
				GSA(j) = value_GSA(iter_max);
				T_GSA(j) = toc;

				tic;
				[gbest_BH,gbestval_BH]= BH_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('BH.mat','value_BH');
				value_BH_mean = value_BH_mean + value_BH;
				BH(j) = value_BH(iter_max);
				T_BH(j) = toc;

		%         
				tic;
				[gbest_BA,gbestval_BA]= BA_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('BA.mat','value_BA'); 
				value_BA_mean = value_BA_mean + value_BA;
				BA(j) = value_BA(iter_max);
				T_BA(j) = toc;

		%         
				tic;
				[gbest_SCA,gbestval_SCA]= SCA_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('SCA.mat','value_SCA');
				value_SCA_mean = value_SCA_mean + value_SCA;
				SCA(j) = value_SCA(iter_max);
				T_SCA(j) = toc;
				
				tic;
				[gbest_DE_levy_func,gbestval_DE_levy_func]= DE_levy_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('DE_levy.mat','value_DE_levy');
				value_DE_levy_mean = value_DE_levy_mean + value_DE_levy;
				DE_levy(j) = value_DE_levy(iter_max);
				T_DE_levy(j) = toc;
				
				tic;
				[gbest_DE_chaotic,gbestval_DE_chaotic]= DE_chaotic_func(fhd,D,pop_size,iter_max,Xmin,Xmax,func_num);
				load('DE_chaotic.mat','value_DE_chaotic');
				value_DE_chaotic_mean = value_DE_chaotic_mean + value_DE_chaotic;
				DE_chaotic(j) = value_DE_chaotic(iter_max);
				T_DE_chaotic(j) = toc;

			end
			
			value_PSO_mean = value_PSO_mean/runs;
			value_DE_mean = value_DE_mean/runs;
			value_SCA_mean = value_SCA_mean/runs;
			value_GA_mean = value_GA_mean/runs;
			value_GSA_mean = value_GSA_mean/runs;
			value_BA_mean = value_BA_mean/runs;
			value_DE_levy_mean = value_DE_levy_mean/runs;
			value_DE_chaotic_mean = value_DE_chaotic_mean/runs;
		%     value_ASO_mean = value_ASO_mean/runs;
			
			value_BH_mean = value_BH_mean/runs;

			if value_DE_chaotic_mean(iter_max) <= value_PSO_mean(iter_max)
				winpso = winpso +1;
			end
			if value_DE_chaotic_mean(iter_max) <= value_DE_mean(iter_max)
				winde = winde +1;
            end
            if value_DE_chaotic_mean(iter_max) <= value_DE_levy_mean(iter_max)
				winDElevy = winDElevy +1;
			end
			if value_DE_chaotic_mean(iter_max) <= value_GA_mean(iter_max)
				winga = winga +1;
			end
			if value_DE_chaotic_mean(iter_max) <= value_GSA_mean(iter_max)
				wingsa = wingsa +1;
			end
		%     if value_DE_chaotic_mean(iter_max) <= value_ASO_mean(iter_max)
		%         winaso = winaso +1;
		%     end
			
			if value_DE_chaotic_mean(iter_max) <= value_BH_mean(iter_max)
				winbh = winbh +1;
			end
			if value_DE_chaotic_mean(iter_max) <= value_BA_mean(iter_max)
				winba = winba +1;
			end
			if value_DE_chaotic_mean(iter_max) <= value_SCA_mean(iter_max)
				winsca = winsca +1;
            end
            
		plot(1:iter_max,log(value_DE_mean),'k--',1:iter_max,log(value_BA_mean),'b-',...
			1:iter_max,log(value_PSO_mean),'b--',1:iter_max,log(value_SCA_mean),'g-.',...
			1:iter_max,log(value_GA_mean),'c-',1:iter_max,log(value_GSA_mean),'g--',...
			1:iter_max,log(value_BH_mean),'c--',...
			1:iter_max,log(value_DE_levy_mean),'--',...
			1:iter_max,log(value_DE_chaotic_mean),'-',...
			'LineWidth',1);
		legend('DE','BA','PSO','SCA','GA','GSA','BH','DE\_levy', 'DE\_chebyshev\_chaotic');%, 'DE\_chaotic'
		%     1:iter_max,value_DE_func_our_mean,'--',...
		%,...
		%    1:iter_max,value_DE_chaotic_mean,'-'
			
		%     gbestval_PFCFO
		%     plot(1:iter_max,value_PSO_mean,'b-',1:iter_max,value_RCFO_mean,'r-','LineWidth',1);
		%     legend('PSO','RCFO');
			xlabel('Number of iterations');
			ylabel('Log of Fitness function value');
			tit = ['Function F',num2str(i)];
			title(tit);
			filename = ['p_DE_',num2str(TN),'_CEC_',num2str(cecversion),'_F',num2str(i),'.fig']
			savefig(filename);
			
			PSO_mean(i) = mean(PSO);
				PSO_best(i) = min(PSO);
				PSO_std(i) = std(PSO);
			DE_mean(i) = mean(DE);
				DE_best(i) = min(DE);
				DE_std(i) = std(DE);
			GA_mean(i) = mean(GA);
				GA_best(i) = min(GA);
				GA_std(i) = std(GA);
			GSA_mean(i) = mean(GSA);
				GSA_best(i) = min(GSA);
				GSA_std(i) = std(GSA);
			BH_mean(i) = mean(BH);
				BH_best(i) = min(BH);
				BH_std(i) = std(BH);
			BA_mean(i) = mean(BA);
				BA_best(i) = min(BA);
				BA_std(i) = std(BA);
			SCA_mean(i) = mean(SCA);
				SCA_best(i) = min(SCA);
				SCA_std(i) = std(SCA);
			DE_levy_mean(i) = mean(DE_levy);
				DE_levy_best(i) = min(DE_levy);
				DE_levy_std(i) = std(DE_levy);
			DE_chaotic_mean(i) = mean(DE_chaotic);
				DE_chaotic_best(i) = min(DE_chaotic);
				DE_chaotic_std(i) = std(DE_chaotic);
				
			wt_pso(i)    = safe_ranksum(DE_chaotic, PSO);
            wt_de(i)     = safe_ranksum(DE_chaotic, DE);
            wt_ga(i)     = safe_ranksum(DE_chaotic, GA);
            wt_gsa(i)    = safe_ranksum(DE_chaotic, GSA);
            wt_bh(i)     = safe_ranksum(DE_chaotic, BH);
            wt_sca(i)    = safe_ranksum(DE_chaotic, SCA);
            wt_ba(i)     = safe_ranksum(DE_chaotic, BA);
            wt_delevy(i) = safe_ranksum(DE_chaotic, DE_levy);

			
			Time_PSO(i) = mean(T_PSO/T0);
			Time_DE(i) = mean(T_DE/T0);
			Time_GA(i) = mean(T_GA/T0);
			Time_GSA(i) = mean(T_GSA/T0);
			Time_BH(i) = mean(T_BH/T0);
			Time_DE_levy(i) = mean(T_DE_levy/T0);
			Time_DE_chaotic(i) = mean(T_DE_chaotic/T0);
			Time_SCA(i) = mean(T_SCA/T0);
			Time_BA(i) = mean(T_BA/T0);
		end
		
		% ¼ÇÂ¼Êý¾Ý
		data = [PSO_mean;PSO_best;PSO_std;...
			DE_mean;DE_best;DE_std;...
			GA_mean;GA_best;GA_std;...
			GSA_mean;GSA_best;GSA_std;...
			BH_mean;BH_best;BH_std;...
		    SCA_mean;SCA_best;SCA_std;...
		    BA_mean;BA_best;BA_std;...
			%rank
		     wt_pso;...
		    wt_de;...
		     wt_ga;...
		     wt_gsa;...
		     wt_bh;...
		     wt_sca;...
		     wt_ba;...
			wt_delevy;
			% time
		     Time_PSO;Time_DE;Time_GA;...
		     Time_GSA;Time_BH;
		     Time_DE_levy;...
		     Time_DE_chaotic;Time_SCA;Time_BA;
			];

		excname = ['EXECL_',num2str(TN),'_CEC_',num2str(cecversion),...
			'_PSO_',num2str(winpso),...
			'_BH_',num2str(winbh),...
			'_GSA_',num2str(wingsa),'_GA_',num2str(winga),...
			'_SCA_',num2str(winsca),'_DE_',num2str(winde),...
			'_DELevy_',num2str(winDElevy),...
			'_BA_',num2str(winba),'.xls'];
		s = xlswrite(excname, data');  


		% clear;

	end % cec±ä»»
end % ²âÊÔ´ÎÊý
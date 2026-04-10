function main_mpsoc()
% =========================================================================
%  MATLAB–MPSoC COMPARABLE OPTIMIZATION STUDY
%  Generates FPGA-compatible results for 8 optimization algorithms:
%
%  PSO, DE, GA, GSA, BA, BH, SCA, DE-Chebyshev-Chaotic
%
%  Pop sizes: 20, 30, 40, 50, 100
%  Functions: 1..8 (Sphere → Ackley)
%  Runs: 10
% =========================================================================

clc; clear; close all;

%% ------------------------------------------------------------------------
% Experiment parameters
% -------------------------------------------------------------------------
D            = 30;
pop_sizes    = [20 30 40 50 100];
numFuncs     = 8;
runs         = 10;
iter_max     = 1000;
fhd          = @mpsoc_funcs;

algorithms = { ...
    'PSO', @PSO_func; ...
    'DE', @DE_func; ...
    'GA', @GA_func; ...
    'GSA', @GSA_func; ...
    'BA', @BA_func; ...
    'BH', @BH_func; ...
    'SCA', @SCA_func; ...
    'DEcheb', @DE_chebyshev_chaotic_func ...
};

%% ------------------------------------------------------------------------
% Benchmark timing baseline (same as FPGA)
% -------------------------------------------------------------------------
tic;
x = 0.55;
for i = 1:1e6
    x = sqrt(exp(log((x + x)/2)^2)) / (x + 2);
end
T0 = toc;

%% ------------------------------------------------------------------------
% Output directory
% -------------------------------------------------------------------------
timestamp = datestr(now,'yyyymmdd_HHMMSS');
root_dir  = ['matlab_software_results_' timestamp];
mkdir(root_dir);

fprintf('\n📁 MATLAB results saved under: %s\n', root_dir);

%% ========================================================================
% MAIN LOOP — population sizes
% ========================================================================
for p = 1:length(pop_sizes)

    pop_size = pop_sizes(p);
    pop_dir = fullfile(root_dir, sprintf('pop_%d', pop_size));
    mkdir(pop_dir);

    fprintf('\n==============================================\n');
    fprintf(' ▶ Population size: %d\n', pop_size);
    fprintf('==============================================\n');

    %% Loop over benchmark functions
    for func_id = 1:numFuncs

        [Xmin, Xmax] = get_bounds(func_id);
        func_name = get_func_name(func_id);
        func_folder = lower(strrep(func_name, ' ', '_'));
        func_dir = fullfile(pop_dir, func_folder);
        mkdir(func_dir);

        fprintf('\n  ▶ Function %d (%s)\n', func_id, func_name);

        %% -------------------------------------------------------------
        % LOOP over runs
        %% -------------------------------------------------------------
        for r = 1:runs
            fprintf('     ➤ Run %d/%d\n', r, runs);

            %% LOOP over algorithms
            for a = 1:size(algorithms,1)

                algo_name = algorithms{a,1};
                algo_func = algorithms{a,2};

                algo_dir = fullfile(func_dir, algo_name);
                if ~exist(algo_dir,'dir'), mkdir(algo_dir); end

                run_dir = fullfile(algo_dir, sprintf('run_%d', r-1));
                mkdir(run_dir);

                %% --------------------
                % Execute algorithm
                %% --------------------
                tic;
                if strcmp(algo_name,'DEcheb')
                    [gbest, gbestval] = algo_func(fhd, D, pop_size, iter_max, Xmin, Xmax, func_id);
                    elapsed = toc;
                    norm_time = elapsed / T0;
                    load('DE_chebyshev_chaotic.mat', 'value_DE_chebyshev_chaotic', 'chaotic_seq');
                    best_cost = value_DE_chebyshev_chaotic(:);
                else
                    [gbest, gbestval] = algo_func(fhd, D, pop_size, iter_max, Xmin, Xmax, func_id);
                    elapsed = toc;
                    norm_time = elapsed / T0;

                    matname = sprintf('%s.mat', algo_name);
                    load(matname); % loads value_<algo>

                    fieldName = sprintf('value_%s', algo_name);
                    best_cost = eval(fieldName);
                    best_cost = best_cost(:);
                end

                best_vector = extract_best_vector(gbest);
                final_cost = gbestval;

                %% --------------------------
                % SAVE CSV FILES
                %% --------------------------

                % CHAOS sequence (DE only)
                if strcmp(algo_name,'DEcheb')
                    fid = fopen(fullfile(run_dir, 'chaos_sequence.csv'),'w');
                    fprintf(fid,"index,value\n");
                    for i = 1:length(chaotic_seq)
                        fprintf(fid,"%d,%f\n",i-1,chaotic_seq(i));
                    end
                    fclose(fid);
                end

                % BEST COST
                fid = fopen(fullfile(run_dir,'best_cost.csv'),'w');
                fprintf(fid,"index,tag,gen,value\n");
                for i = 1:length(best_cost)
                    fprintf(fid,"%d,best_cost,%d,%e\n",i-1,i-1,best_cost(i));
                end
                fclose(fid);

                % BEST VECTOR
                fid = fopen(fullfile(run_dir,'best_vector.csv'),'w');
                fprintf(fid,"index,tag,gen,value\n");
                for i = 1:length(best_vector)
                    fprintf(fid,"%d,best_vector,%d,%e\n",i-1,iter_max,best_vector(i));
                end
                fclose(fid);

                % FINAL COST
                fid = fopen(fullfile(run_dir,'final_cost.csv'),'w');
                fprintf(fid,"index,tag,gen,value\n");
                fprintf(fid,"0,final_cost,%d,%e\n",iter_max,final_cost);
                fclose(fid);

                % LOG FILE
                fid = fopen(fullfile(run_dir,'log.txt'),'w');
                fprintf(fid,"Algorithm: %s\n", algo_name);
                fprintf(fid,"Function: %s\nRun: %d\n", func_name, r);
                fprintf(fid,"num_dimensions: %d\n", D);
                fprintf(fid,"population_size: %d\n", pop_size);
                fprintf(fid,"max_generations: %d\n", iter_max);
                fprintf(fid,"Time (Seconds): %.10f\n", elapsed);
                fprintf(fid,"norm_time: %.10f\n", norm_time);
                fclose(fid);

            end % algorithm loop
        end % run loop
    end % function loop
end % pop-size loop

fprintf('\n🎉 MATLAB MPSoC-style data generation complete!\n');
fprintf('📁 Data stored in: %s\n', root_dir);

end

%% ========================================================================
% Helper: human-readable function names
% ========================================================================
function name = get_func_name(id)
names = {
    'sphere'
    'schwefel_1_2'
    'schwefel_2_21'
    'schwefel_2_22'
    'rosenbrock'
    'dixon_price'
    'rastrigin'
    'ackley'
};
name = names{id};
end
